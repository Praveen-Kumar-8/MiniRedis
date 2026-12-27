#include <bits/stdc++.h>
#include "../include/MiniRedis.h"
#include <string>
#include <optional>
#include <unordered_map>
#include <fstream>
#include <ctime>

MiniRedis::MiniRedis(size_t cap){
    capacity = cap;
    head = nullptr;
    tail = nullptr;
}

void MiniRedis::set(const std::string& key,const std::string& value, int ttl) {
    auto it = database.find(key);
    Node* ptr = nullptr;
    if(it != database.end()){
        Node* temp = it->second;
        temp->value = value;
        
        ptr = temp;
        movetoFront(temp);
    }else{
        Node* temp = new Node(key,value);
        database[key] = temp;
        temp->next = head; 
        if(head) head->prev = temp;

        if(!head) tail = temp;

        head = temp;
        ptr = temp;
        
        if(database.size() > capacity){
            std::string k = tail->key;
            database.erase(k);
            removeNode(tail);
        }
    }

    if(ttl == -1){
        ptr->expiry = std::chrono::system_clock::time_point::max();
    }else{
        ptr->expiry = std::chrono::system_clock::now() + std::chrono::seconds(ttl);
    }
}

std::optional<std::string> MiniRedis::get(const std::string& key){
    auto it = database.find(key);
    if(it != database.end()){
        Node* temp = it->second;

        if(temp->expiry > std::chrono::system_clock::now()){
            movetoFront(temp);
            return temp->value;
        }else{
            remove(key);
            return std::nullopt;
        }
    }   
    return std::nullopt;
}

bool MiniRedis::remove(const std::string& key){
    auto it = database.find(key);
    if(it != database.end()) removeNode(it->second);
    return database.erase(key) > 0;
    // erase does both the functions of finding and then deleting it, if it deletes the 1 other then 0;    
}

MiniRedis::~MiniRedis(){
    // Can access database, head and tail directly.
    clear();
}

size_t MiniRedis::size() const {
    return database.size();
}

void MiniRedis::clear(){
    database.clear();

    Node* temp = head;
    head = nullptr;
    tail = nullptr;

    while(temp){
        Node* nex = temp;
        temp = temp->next;
        delete nex;
    }
}

void MiniRedis::save() {
    std::ofstream file("dump.txt");

    if (!file.is_open()) return;

    Node* ptr = head;

    while (ptr) {
        if (ptr->expiry == std::chrono::system_clock::time_point::max()) {
            file << ptr->key << " " << ptr->value << " " << -1 << "\n";
        }
        else {
            std::time_t expiryTime =
                std::chrono::system_clock::to_time_t(ptr->expiry);

            if (ptr->expiry > std::chrono::system_clock::now()) {
                file << ptr->key << " " << ptr->value << " "
                     << expiryTime << "\n";
            }
        }

        ptr = ptr->next;
    }
}

void MiniRedis::load() {
    std::ifstream file("dump.txt");

    if (!file.is_open()) return;

    std::string key, value;
    long long expiryTimestamp;

    while (file >> key >> value >> expiryTimestamp) {

        if (expiryTimestamp == -1) {
            set(key, value);
        }
        else {
            std::time_t currentTime = std::time(nullptr);

            long long remaining = expiryTimestamp - currentTime;

            if (remaining > 0) {
                set(key, value, static_cast<int>(remaining));
            }
        }
    }
}

std::string MiniRedis::executeCommand(const std::string& command){
    std::istringstream iss(command);
    std::string cmd;

    if(!(iss >> cmd)){
        return "";
    }

    if(cmd == "add"){   
        std::string key,value;
        int ttl;
        if(!(iss >> key >> value >> ttl)){
            return "Invalid Arguments";
        }

        std::string extra;
        if (iss >> extra) {
            return "Extra Arguments";
        }

        if(ttl < -1){
            return "Invalid LifeTime";
        }

        set(key,value,ttl);
        return "Added";
    }else if(cmd == "show"){
        std::string key;
        if(!(iss >> key)){
            return "Invalid Arguments";
        }

        std::string extra;
        if (iss >> extra) {
            return "Extra arguments";
        }

        std::optional<std::string> ans = get(key);
        if(ans.has_value()){
            return ans.value();
        }else{
            return "Didn't exist";
        }
    }else if(cmd == "remove"){
        std::string key;
        if(!(iss >> key)){
            return "Invalid Arguments";
        }

        std::string extra;
        if (iss >> extra) {
            return "Extra arguments";
        }

        if(remove(key)){
            return "Deletion successful";
        }else{
            return "Deletion unsuccessful";
        }
    }else if(cmd == "size"){
        std::string extra;
        if (iss >> extra) {
            return "Extra arguments";
        }
        size_t s = size();
        return std::to_string(s);

    }else if(cmd == "clear"){
        std::string extra;
        if (iss >> extra) {
            return "Extra arguments";
        }
        clear();
        return "Cleared";
    }else if(cmd == "help" || cmd == "Help"){
        std::string ans = "Available Commands: \n";
        ans += "add <key> <value> [ttl] - Add or update a key\n";
        ans += "show <key>              - Retrieve a value\n";
        ans += "remove <key>            - Delete a key\n"; 
        ans += "ttl <key>               - Display Time remaining till expire\n";
        ans += "showall                 - Display all keys\n";
        ans += "size                    - Display number of keys\n";
        ans += "clear                   - Delete all keys\n";
        ans += "help                    - Display this help\n";
        ans += "shutdown                - Stop the Server\n";

        return ans;
    }else if(cmd == "showall"){
        std::string ans = "";
        Node* ptr = head;
        while(ptr){
            ans += "KEY -> " + ptr->key + "\n";
            ans += "VALUE -> " + ptr->value + "\n";
            std::time_t expiryTime = std::chrono::system_clock::to_time_t(ptr->expiry);
            ans += "EXP-TIME -> ";
            ans += std::ctime(&expiryTime);

            ptr = ptr->next;
        }

        return ans;
    }else if(cmd == "ttl" || cmd == "TTL"){
        std::string key;
        iss >> key;

        std::string extra;
        if(iss >> extra){
            return "Extra Arguments";
        }

        auto it = database.find(key);
        if(it == database.end()){
            return "Key doesn't Exists (OR) key Already Expired";
        }
        Node* ptr = it->second;

        if(ptr->expiry == std::chrono::system_clock::time_point::max()) {
            return "Key Can't Expire";
        }

        if(ptr->expiry <= std::chrono::system_clock::now()){
            remove(key);
            return "Key Already Expired";
        }

        auto remaining = std::chrono::duration_cast<std::chrono::seconds>(
            ptr->expiry - std::chrono::system_clock::now()
        );

        return std::to_string(remaining.count()) + " seconds";
    }else{
        return "Wrong Command";
    }
}

