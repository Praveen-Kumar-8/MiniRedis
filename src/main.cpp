#include <bits/stdc++.h>
#include "../include/MiniRedis.h"
#include <string>
#include <optional>
#include <unordered_map>
// #include <thread>

using namespace std;

int main(){
    ios::sync_with_stdio(0);
    cin.tie(0);

    freopen("src/input.txt", "r", stdin);
    freopen("src/output.txt", "w", stdout);

    MiniRedis M(3);
    M.load();

    string line;

    while(getline(cin, line)){
        cout << M.executeCommand(line) << "\n";
    }
    M.save();
}