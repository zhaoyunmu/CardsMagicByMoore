#include "Card.h"

// 根据花色与点数拼接可打印的描述字符串
// 例：Suit::SPADE + Rank::ACE  ->  "SA"
//     Suit::HEART + Rank::TEN  ->  "H0" （十用0表示，保证单字符对齐）
template<typename S, typename R>
Card<S, R>::Card(S s, R r) : suit(s), rank(r) {
    std::string suitStr;
    switch (suit) {
    case Suit::SPADE:   suitStr = "S"; break;
    case Suit::HEART:   suitStr = "H"; break;
    case Suit::DIAMOND: suitStr = "D"; break;
    case Suit::CLUB:    suitStr = "C"; break;
    default:            suitStr = "?"; break;
    }

    std::string rankStr;
    int rNum = static_cast<int>(rank);
    if (rNum >= 2 && rNum < 10) {
        rankStr = std::to_string(rNum);
    }
    else {
        switch (rank) {
        case Rank::TEN:  rankStr = "0"; break;
        case Rank::ACE:  rankStr = "A"; break;
        case Rank::JACK: rankStr = "J"; break;
        case Rank::QUEEN:rankStr = "Q"; break;
        case Rank::KING: rankStr = "K"; break;
        default:         rankStr = "?"; break;
        }
    }
    desc = suitStr + rankStr;
}

// 相等判断：花色与点数完全一致才算相同卡牌
template<typename S, typename R>
bool Card<S, R>::operator==(const Card& other) const {
    return suit == other.suit && rank == other.rank;
}

template<typename S, typename R>
bool Card<S, R>::operator!=(const Card& other) const {
    return !(*this == other);
}

// 大小比较：先按点数排序，点数相同再按花色排序
template<typename S, typename R>
bool Card<S, R>::operator<(const Card& other) const {
    if (rank != other.rank) return rank < other.rank;
    return suit < other.suit;
}

template<typename S, typename R>
bool Card<S, R>::operator>(const Card& other) const {
    return other < *this;
}

template<typename S, typename R>
std::string Card<S, R>::getDesc() const {
    return desc;
}

// 显式实例化 — 必须添加，保证链接器能找到模板实现代码
template class Card<Suit, Rank>;