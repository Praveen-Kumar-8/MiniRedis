#pragma once

#include <bits/stdc++.h>
#include <string>
#include <unordered_map>
#include <optional>
#include <chrono>

typedef struct Node{
    std::string key;
    std::string value;
    std::chrono::system_clock::time_point expiry;
    struct Node* next;
    struct Node* prev;
    
    Node(const std::string& k,const std::string& v) : key(k), value(v), 
    expiry(std::chrono::system_clock::time_point::max()), next(nullptr), prev(nullptr) {}
}Node;

class MiniRedis {
private:
    size_t capacity;

    std::unordered_map<std::string, Node*> database;
    Node* head;
    Node* tail;

public:
    MiniRedis(size_t cap);

    void set(const std::string& key, const std::string& value, int ttl = -1);

    std::optional<std::string> get(const std::string& key);

    bool remove(const std::string& key);

    void movetoFront(Node* node){
        if(!node || !node->prev){
            return;
        }

        if(node == tail && node->prev){
            tail = tail->prev;
        }

        Node* pre = node->prev;
        Node* nex = node->next;

        pre->next = nex;
        if(nex) nex->prev = pre;

        node->prev = nullptr;
        node->next = head;
        head->prev = node;
        head = node;
    }

    void removeNode(Node* node){
        Node* pre = node->prev;
        Node* nex = node->next;

        if(head == node) head = head->next;
        if(tail == node) tail = tail->prev;

        if(pre) pre->next = nex;
        if(nex) nex->prev = pre;

        node->prev = node->next = nullptr;
        delete node;
    }

    ~MiniRedis();

    size_t size() const;

    void clear();

    void save();

    void load();

    std::string executeCommand(const std::string& command);
};