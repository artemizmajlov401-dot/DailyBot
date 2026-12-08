
#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <thread>
#include <chrono>
#include <curl/curl.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

const std::string TOKEN = "9064167844:AAGAlo8nVaAEuPTvyCLD3oN34R86rY6L-5M";

const std::string API = "https://api.telegram.org/bot" + TOKEN + "/";

size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* output) {
    output->append((char*)contents, size * nmemb);
    return size * nmemb;
}

std::string Request(const std::string& url, const std::string& post = "") {
    CURL* curl = curl_easy_init();

    if (!curl)
        return "";

    std::string response;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 40L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

    if (!post.empty()) {
        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)post.size());
        curl_easy_perform(curl);

        curl_slist_free_all(headers);
    } else {
        curl_easy_perform(curl);
    }

    curl_easy_cleanup(curl);
    return response;
}

void SendMessage(long long chatId, const std::string& text) {
    json data = {
        {"chat_id", chatId},
        {"text", text}
    };

    Request(API + "sendMessage", data.dump());
}

std::string RandomItem(const std::vector<std::string>& items) {
    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<size_t> distribution(0, items.size() - 1);

    return items[distribution(generator)];
}

void HandleMessage(long long chatId, const std::string& text) {
    if (text == "/start") {
        SendMessage(chatId,
            "Привет! Я DailyBot.\n\n"
            "Я твой повседневный помощник.\n\n"
            "Доступные команды:\n"
            "/joke — случайная шутка\n"
            "/fact — интересный факт\n"
            "/quote — цитата дня\n"
            "/help — помощь\n"
            "/about — обо мне");
    }
    else if (text == "/help") {
        SendMessage(chatId,
            "Список команд:\n\n"
            "/start — запуск бота\n"
            "/joke — шутка\n"
            "/fact — интересный факт\n"
            "/quote — случайная цитата\n"
            "/about — информация");
    }
    else if (text == "/joke") {
        SendMessage(chatId, RandomItem({
            "Почему программист не любит природу? Там слишком много багов!",
            "— Как дела?\n— Компилируются!",
            "Оптимист видит свет в конце туннеля. Программист проверяет, не ошибка ли это."
        }));
    }
    else if (text == "/fact") {
        SendMessage(chatId, RandomItem({
            "У осьминога три сердца.",
            "Банан с ботанической точки зрения является ягодой.",
            "Мёд при правильном хранении может сохраняться очень долго.",
            "У жирафа столько же шейных позвонков, сколько у человека — семь."
        }));
    }
    else if (text == "/quote") {
        SendMessage(chatId, RandomItem({
            "«Знание — сила».",
            "«Дорогу осилит идущий».",
            "«Всё великое начинается с малого».",
            "«Лучший способ предсказать будущее — создать его»."
        }));
    }
    else if (text == "/about") {
        SendMessage(chatId,
            "DailyBot\n\n"
            "Повседневный Telegram-помощник.\n"
            "Разработан на C++20.\n"
            "Работает через Telegram Bot API.");
    }
    else {
        SendMessage(chatId,
            "Я пока не знаю такую команду.\n"
            "Напиши /help, чтобы посмотреть доступные команды.");
    }
}

int main() {
    curl_global_init(CURL_GLOBAL_DEFAULT);

    std::cout << "DailyBot is starting..." << std::endl;

    long long offset = 0;

    while (true) {
        try {
            std::string response = Request(
                API + "getUpdates?offset=" + std::to_string(offset) +
                "&timeout=30"
            );

            if (response.empty()) {
                std::this_thread::sleep_for(std::chrono::seconds(3));
                continue;
            }

            json updates = json::parse(response);

            if (!updates.value("ok", false))
                continue;

            for (const auto& update : updates["result"]) {
                offset = update["update_id"].get<long long>() + 1;

                if (!update.contains("message"))
                    continue;

                const auto& message = update["message"];

                if (!message.contains("text") ||
                    !message.contains("chat"))
                    continue;

                long long chatId =
                    message["chat"]["id"].get<long long>();

                std::string text =
                    message["text"].get<std::string>();

                HandleMessage(chatId, text);
            }
        }
        catch (const std::exception& error) {
            std::cerr << "Error: " << error.what() << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(3));
        }
    }

    curl_global_cleanup();
    return 0;
}

