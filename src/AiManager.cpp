//
// Created by svkol on 2026-02-15.
//

#include "AiManager.h"
#include <iostream>
#include <sstream>
#include <curl/curl.h>

static size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

AiManager::AiManager() : isProcessing(false), systemPrompt("You are a cute, friendly AI pet named Buddy. "
"You're playful, affectionate, and love to chat with your friend. "
"Keep responses very short (1-2 sentences). "
"You have needs like hunger, energy, and hygiene that your owner takes care of."
"If they are getting low you should remind your friend to take care of them"){
    curl_global_init(CURL_GLOBAL_DEFAULT);
}

AiManager::~AiManager(){
    if (requestThreasd.joinable()) requestThreasd.join();
    curl_global_cleanup();
}

void AiManager::init(const std::string& key, const std::string& endpoint){
    apiKey = key;
    apiEndPoint = endpoint;
}

void AiManager::sendMessage(const std::string& message){
    if (isProcessing){
        std::cout << "Already processing request..." << std::endl;
        return;
    }

    converstationHistory.push_back({"user", message});

    isProcessing = true;

    if (requestThreasd.joinable()){
        requestThreasd.join();
    }

    requestThreasd = std::thread([this](){  // Remove 'message' capture
        std::string response = makeAPIRequest("");  // Pass empty string

        isProcessing = false;  // Set this BEFORE callback

        if (!response.empty()){
            converstationHistory.push_back({"assistant", response});

            if (responseCallback){
                responseCallback(response);
            }
        }
    });
}

void AiManager::setResposneCallback(std::function<void(const std::string&)> callback){
    responseCallback = callback;
}

void AiManager::clearHistory(){
    converstationHistory.clear();
    std::cout << "Conversation history has been cleared" << std::endl;
}

void AiManager::setSystemPrompt(const std::string& prompt){
    systemPrompt = prompt;
}

std::string AiManager::makeAPIRequest(const std::string& userMessage){
    CURL* curl = curl_easy_init();
    if (!curl){
        std::cerr << "Failed to initialize CURL" << std::endl;
        return "";
    }

    std::string responseString;

    // Build JSON for Ollama API
    std::ostringstream jsonBody;
    jsonBody << "{"
         << "\"model\": \"qwen2.5-coder:latest\","  // Changed this line
         << "\"prompt\": \"" << escapeJson(systemPrompt) << "\\n\\n";

    // Add conversation history
    for (const auto& msg : converstationHistory){
        if (msg.role == "user") {
            jsonBody << "User: " << escapeJson(msg.content) << "\\n";
        } else {
            jsonBody << "Assistant: " << escapeJson(msg.content) << "\\n";
        }
    }

    jsonBody << "\\nAssistant:\","
             << "\"stream\": false"
             << "}";

    std::string jsonString = jsonBody.str();

    // Debug output
    std::cout << "Sending to Ollama: " << jsonString << std::endl;

    struct curl_slist* headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    // Ollama runs locally on port 11434
    curl_easy_setopt(curl, CURLOPT_URL, "http://localhost:11434/api/generate");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonString.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseString);

    CURLcode res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        std::cerr << "CURL request failed: " << curl_easy_strerror(res) << std::endl;
    } else {
        std::cout << "Ollama Response: " << responseString << std::endl;
    }

    // Cleanup
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    // Parse response
    return parseOllamaResponse(responseString);
}

std::string AiManager::parseOllamaResponse(const std::string& jsonResponse){
    // Ollama returns: {"model":"qwen2.5","response":"text here",...}
    size_t responsePos = jsonResponse.find("\"response\":");
    if (responsePos == std::string::npos) {
        std::cerr << "Failed to parse Ollama response - no 'response' field found" << std::endl;
        std::cerr << "Full Response: " << jsonResponse << std::endl;
        return "Sorry, I couldn't understand that!";
    }

    size_t startQuote = jsonResponse.find("\"", responsePos + 11);
    size_t endQuote = startQuote + 1;

    // Find the actual end quote (handle escaped quotes)
    while (endQuote < jsonResponse.length()) {
        if (jsonResponse[endQuote] == '"' && jsonResponse[endQuote - 1] != '\\') {
            break;
        }
        endQuote++;
    }

    if (startQuote != std::string::npos && endQuote != std::string::npos) {
        std::string extracted = jsonResponse.substr(startQuote + 1, endQuote - startQuote - 1);

        // Unescape JSON strings
        std::string result;
        for (size_t i = 0; i < extracted.length(); ++i) {
            if (extracted[i] == '\\' && i + 1 < extracted.length()) {
                switch (extracted[i + 1]) {
                    case 'n': result += '\n'; ++i; break;
                    case 'r': result += '\r'; ++i; break;
                    case 't': result += '\t'; ++i; break;
                    case '"': result += '"'; ++i; break;
                    case '\\': result += '\\'; ++i; break;
                    default: result += extracted[i]; break;
                }
            } else {
                result += extracted[i];
            }
        }

        return result;
    }

    return "Hmm, I'm not sure what to say!";
}

// Helper function to escape JSON strings
std::string AiManager::escapeJson(const std::string& str) {
    std::ostringstream escaped;
    for (char c : str) {
        switch (c) {
            case '"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default: escaped << c; break;
        }
    }
    return escaped.str();
}

std::string AiManager::parseResponse(const std::string& jsonResponse){
    // Look for the text content in the response
    size_t textPos = jsonResponse.find("\"text\":");
    if (textPos == std::string::npos) {
        std::cerr << "Failed to parse response - no 'text' field found" << std::endl;
        std::cerr << "Full Response: " << jsonResponse << std::endl;
        return "Sorry, I couldn't understand that!";
    }

    size_t startQuote = jsonResponse.find("\"", textPos + 7);
    size_t endQuote = jsonResponse.find("\"", startQuote + 1);

    if (startQuote != std::string::npos && endQuote != std::string::npos) {
        std::string extracted = jsonResponse.substr(startQuote + 1, endQuote - startQuote - 1);

        // Unescape JSON strings
        std::string result;
        for (size_t i = 0; i < extracted.length(); ++i) {
            if (extracted[i] == '\\' && i + 1 < extracted.length()) {
                switch (extracted[i + 1]) {
                    case 'n': result += '\n'; ++i; break;
                    case 'r': result += '\r'; ++i; break;
                    case 't': result += '\t'; ++i; break;
                    case '"': result += '"'; ++i; break;
                    case '\\': result += '\\'; ++i; break;
                    default: result += extracted[i]; break;
                }
            } else {
                result += extracted[i];
            }
        }

        return result;
    }

    return "Hmm, I'm not sure what to say!";
}