#pragma once
#include "Card.h"
#include <iostream>
#include <thread>
#include <chrono>


// 具备深拷贝特性的卡牌指针动态数组。
// T 通常为 Card<Suit, Rank> 类型。
// 支持分为三叠发牌（所有魔术的核心发牌操作），
// 同时包含幸运停留魔术所需的工具函数。
template<typename T>
class Deck {
private:
    T** cards;       // 动态指针数组 — 每张卡牌归属当前牌堆管理
    int size;        // 当前卡牌数量
    int capacity;    // 分配的容量上限（addCard时自动扩容）

public:
    // 构造 / 深拷贝
    Deck(int cap = 21);
    Deck(const Deck& other);
    Deck& operator=(const Deck& other);
    ~Deck();

    // 运算符重载
    Deck operator+(const Deck& other) const;  // 拼接两个牌堆
    Deck operator-(const T& card) const;       // 生成移除指定卡牌后的副本
    Deck operator*(int n) const;               // 将牌堆重复n份

    // 核心发牌：循环分发卡牌至三叠
    void splitIntoThreePiles(Deck& pile1, Deck& pile2, Deck& pile3);

    // 访问 / 修改接口
    T& getCard(int index) const;
    void addCard(const T& card);
    int getSize() const;

    // 幸运停留魔术工具函数
    void removeFirstCard();                  // 删除第一张卡牌，剩余卡牌前移
    void insertFirstNAfterM(int n, int m);   // 前n张卡牌移动至剩余第m张卡牌后方

    // 逐张打印卡牌并附带短暂延时（动画效果）
    friend std::ostream& operator<<(std::ostream& os, const Deck& deck) {
        for (int i = 0; i < deck.size; ++i) {
            os << *deck.cards[i] << "  ";
            os.flush();
            std::this_thread::sleep_for(std::chrono::milliseconds(80));
        }
        return os;
    }
};