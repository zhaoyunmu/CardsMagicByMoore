#pragma once
#include <iostream>
#include <string>

// ---- 代表标准52张扑克牌的花色与点数枚举 ----

enum class Suit {
    SPADE, HEART, DIAMOND, CLUB, NONE
};

enum class Rank {
    ACE = 1, TWO, THREE, FOUR, FIVE, SIX, SEVEN,
    EIGHT, NINE, TEN, JACK, QUEEN, KING, NONE
};

// ---- 模板卡牌类 ----
// S = 花色类型，R = 点数类型。主要实例化：Card<Suit, Rank>。
// 使用ANSI颜色打印：黑桃/梅花蓝色显示，红桃/方块红色显示。
template<typename S, typename R>
class Card {
private:
    S suit;
    R rank;
    std::string desc;      // 可打印字符串，例如 "SA", "H10", "CK"

public:
    Card(S s = S(), R r = R());

    // 比较运算符
    bool operator==(const Card& other) const;
    bool operator!=(const Card& other) const;
    bool operator<(const Card& other) const;
    bool operator>(const Card& other) const;

    // 带ANSI色彩的流输出
    friend std::ostream& operator<<(std::ostream& os, const Card<S, R>& card) {
        if (card.suit == Suit::SPADE || card.suit == Suit::CLUB)
            os << "\033[34m" << card.desc << "\033[0m";   // 蓝色
        else if (card.suit == Suit::HEART || card.suit == Suit::DIAMOND)
            os << "\033[31m" << card.desc << "\033[0m";   // 红色
        else
            os << card.desc;
        return os;
    }

    std::string getDesc() const;

    // 用于序列化（存档/读档）
    S getSuit() const { return suit; }
    R getRank() const { return rank; }
};