//
// Created by svkol on 2026-02-15.
//

#ifndef AIMANAGER_H
#define AIMANAGER_H

#include <string>
#include <vector>
#include <functional>
#include <thread>
#include <atomic>

struct ChatMessage{
    std::string role;
    std::string content;
};

class AiManager {

private:
    std::string apiKey, apiEndPoint;
    std::vector<ChatMessage> converstationHistory;

    std::atomic<bool> isProcessing;
    std::thread requestThreasd;

    std::function <void (const std::string) > responseCallback;

public:
    AiManager();
    ~AiManager();

    void init(const std::string& key, const std::string& endpoint);

    void sendMessage(const std::string& message);

    void setResposneCallback(std::function<void(const std::string&)> callback);

    void clearHistory();

    const std::vector<ChatMessage>& getHistory() const{return converstationHistory;}

    bool isRequestPending() const{return isProcessing;}

    void setSystemPrompt(const std::string& prompt);

private:
    std::string systemPrompt;

    std::string makeAPIRequest(const std::string& userMessage);
    std::string parseOllamaResponse(const std::string& jsonResponse);

    std::string escapeJson(const std::string& str);

    std::string parseResponse(const std::string& jsonResponse);

};


#endif //AIMANAGER_H