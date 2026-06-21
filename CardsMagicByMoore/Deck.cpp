#include "Deck.h"

// 创建指定容量的空牌堆，addCard函数会自动扩容
template<typename T>
Deck<T>::Deck(int cap) : size(0), capacity(cap) {
    cards = new T * [capacity]();
}

// 深拷贝构造 — 每张卡牌都会单独克隆一份
template<typename T>
Deck<T>::Deck(const Deck& other) : size(other.size), capacity(other.capacity) {
    cards = new T * [capacity]();
    for (int i = 0; i < size; ++i)
        cards[i] = new T(*other.cards[i]);
}

// 赋值运算符：释放原有卡牌内存，再从源牌堆深拷贝
template<typename T>
Deck<T>& Deck<T>::operator=(const Deck& other) {
    if (this != &other) {
        for (int i = 0; i < size; ++i) delete cards[i];
        delete[] cards;

        size = other.size;
        capacity = other.capacity;
        cards = new T * [capacity]();
        for (int i = 0; i < size; ++i)
            cards[i] = new T(*other.cards[i]);
    }
    return *this;
}

// 析构函数：释放所有卡牌，再释放指针数组
template<typename T>
Deck<T>::~Deck() {
    for (int i = 0; i < size; ++i) delete cards[i];
    delete[] cards;
}

// 拼接运算符：当前牌堆在后接另一副牌堆
template<typename T>
Deck<T> Deck<T>::operator+(const Deck& other) const {
    Deck result(capacity + other.capacity);
    for (int i = 0; i < size; ++i) result.addCard(*cards[i]);
    for (int i = 0; i < other.size; ++i) result.addCard(*other.cards[i]);
    return result;
}

// 差集运算符：复制所有卡牌，剔除指定卡牌
template<typename T>
Deck<T> Deck<T>::operator-(const T& card) const {
    Deck result(capacity);
    for (int i = 0; i < size; ++i)
        if (!(*cards[i] == card)) result.addCard(*cards[i]);
    return result;
}

// 将整副牌重复n份
template<typename T>
Deck<T> Deck<T>::operator*(int n) const {
    Deck result(capacity * n);
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < size; ++i)
            result.addCard(*cards[i]);
    return result;
}

// 发牌：第i张卡牌分配至第i%3叠，模拟逐一循环发牌逻辑
template<typename T>
void Deck<T>::splitIntoThreePiles(Deck& pile1, Deck& pile2, Deck& pile3) {
    for (int i = 0; i < size; ++i) {
        switch (i % 3) {
        case 0: pile1.addCard(*cards[i]); break;
        case 1: pile2.addCard(*cards[i]); break;
        case 2: pile3.addCard(*cards[i]); break;
        }
    }
}

template<typename T>
T& Deck<T>::getCard(int i) const { return *cards[i]; }

// 在末尾新增卡牌，空间不足时自动扩容
template<typename T>
void Deck<T>::addCard(const T& card) {
    if (size >= capacity) {
        int newCap = capacity * 2 + 1;
        T** newCards = new T * [newCap]();
        for (int i = 0; i < size; ++i) newCards[i] = cards[i];
        delete[] cards;
        cards = newCards;
        capacity = newCap;
    }
    cards[size] = new T(card);
    ++size;
}

template<typename T>
int Deck<T>::getSize() const { return size; }

// 删除第一张卡牌，后续卡牌全部向前补齐
template<typename T>
void Deck<T>::removeFirstCard() {
    if (size <= 0) return;
    delete cards[0];
    for (int i = 1; i < size; ++i) cards[i - 1] = cards[i];
    cards[size - 1] = nullptr;
    size--;
}

// 取出前n张卡牌，插入到剩余卡牌的第m张后方
// 示例：[1 2 3 4 5 6 7 8]，n=3，m=3 → [4 5 6 1 2 3 7 8]
template<typename T>
void Deck<T>::insertFirstNAfterM(int n, int m) {
    if (n <= 0 || m < 0 || n >= size) return;

    // 暂存前n张卡牌指针
    T** saved = new T * [n];
    for (int i = 0; i < n; ++i) saved[i] = cards[i];

    // 剩余卡牌向前平移，填补空缺
    int remaining = size - n;
    for (int i = 0; i < remaining; ++i) cards[i] = cards[i + n];

    // 从m位置向后腾出n个空位
    for (int i = remaining - 1; i >= m; --i) cards[i + n] = cards[i];

    // 将暂存的卡牌插入到m起始位置
    for (int i = 0; i < n; ++i) cards[m + i] = saved[i];

    delete[] saved;
    // 卡牌总数不变（取出后重新插入）
}

// 模板显式实例化 — 必须添加，保证链接器找到模板实现
template class Deck<Card<Suit, Rank>>;