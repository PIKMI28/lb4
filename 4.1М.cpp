#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <algorithm>
#include <random>
#include <stdexcept>
#include <sstream>  

enum class Suit {
    HEARTS,     // Червы
    DIAMONDS,   // Бубны
    CLUBS,      // Трефы
    SPADES      // Пики
};

enum class Rank {
    TWO = 2, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE, TEN,
    JACK, QUEEN, KING, ACE
};

class Card {
private:
    Suit suit;
    Rank rank;
    bool isFaceUp;

public:
    Card(Suit s, Rank r) : suit(s), rank(r), isFaceUp(true) {}

    // Константные методы для получения информации
    int getValue() const {
        if (rank == Rank::JACK || rank == Rank::QUEEN || rank == Rank::KING) {
            return 10;
        }
        else if (rank == Rank::ACE) {
            return 11;
        }
        else {
            return static_cast<int>(rank);
        }
    }

    Rank getRank() const { return rank; }
    Suit getSuit() const { return suit; }
    bool isAce() const { return rank == Rank::ACE; }
    bool isSeven() const { return rank == Rank::SEVEN; }
    bool isFaceUpCard() const { return isFaceUp; }  // Константный метод

    // Не константные методы для изменения состояния
    void flip() { isFaceUp = !isFaceUp; }

    // Дружественная функция для вывода
    friend std::ostream& operator<<(std::ostream& os, const Card& card);

    // Проверка на 777 (три семерки) - статический метод
    static bool isTripleSeven(const std::vector<Card>& cards) {
        if (cards.size() != 3) return false;
        return std::all_of(cards.begin(), cards.end(),
            [](const Card& c) { return c.isSeven(); });
    }
};

// Перегрузка оператора вывода
std::ostream& operator<<(std::ostream& os, const Card& card) {
    if (!card.isFaceUpCard()) {  // Используем константный метод
        os << "??";
        return os;
    }

    // Вывод значения
    switch (card.getRank()) {
    case Rank::JACK: os << 'J'; break;
    case Rank::QUEEN: os << 'Q'; break;
    case Rank::KING: os << 'K'; break;
    case Rank::ACE: os << 'A'; break;
    default: os << card.getValue();
    }

    // Вывод масти
    switch (card.getSuit()) {
    case Suit::HEARTS: os << "\u2665"; break;   // ♥
    case Suit::DIAMONDS: os << "\u2666"; break; // ♦
    case Suit::CLUBS: os << "\u2663"; break;    // ♣
    case Suit::SPADES: os << "\u2660"; break;   // ♠
    }

    return os;
}


class Deck {
private:
    std::vector<Card> cards;
    std::default_random_engine rng;

public:
    Deck(int deckCount = 1, bool use52 = false) {
        std::random_device rd;
        rng.seed(rd());

        // Создание нескольких колод
        for (int d = 0; d < deckCount; ++d) {
            for (int s = 0; s < 4; ++s) {
                Suit suit = static_cast<Suit>(s);
                // Для 36 карт начинаем с ШЕСТЕРКИ, для 52 - с ДВОЙКИ
                int startRank = use52 ? 2 : 6;
                int endRank = 14; // До ТУЗА

                for (int r = startRank; r <= endRank; ++r) {
                    cards.emplace_back(suit, static_cast<Rank>(r));
                }
            }
        }
        shuffle();
    }

    void shuffle() {
        std::shuffle(cards.begin(), cards.end(), rng);
    }

    Card draw() {
        if (cards.empty()) {
            throw std::runtime_error("Колода пуста!");
        }
        Card card = cards.back();
        cards.pop_back();
        return card;
    }

    size_t size() const { return cards.size(); }
    bool isEmpty() const { return cards.empty(); }

    // Для адаптера - возвращаем копию, а не ссылку
    std::vector<Card> getCards() const { return cards; }

    // Метод для получения верхних карт без удаления
    std::vector<Card> peekTopCards(int count) const {
        std::vector<Card> result;
        count = std::min(count, static_cast<int>(cards.size()));

        for (int i = cards.size() - 1; i >= 0 && result.size() < static_cast<size_t>(count); --i) {
            result.push_back(cards[i]);
        }

        return result;
    }
};


class Player {
protected:
    std::vector<Card> hand;
    std::string name;
    int bet;
    bool isStanding;

public:
    Player(const std::string& n) : name(n), bet(0), isStanding(false) {}
    virtual ~Player() = default;

    void addCard(Card card) {
        hand.push_back(card);
    }

    void clearHand() {
        hand.clear();
        isStanding = false;
    }

    int calculateScore() const {
        int score = 0;
        int aceCount = 0;

        for (const auto& card : hand) {
            int value = card.getValue();
            score += value;
            if (card.isAce()) {
                aceCount++;
            }
        }

        // Преобразуем тузы из 11 в 1 при переборе
        while (score > 21 && aceCount > 0) {
            score -= 10;
            aceCount--;
        }

        return score;
    }

    const std::vector<Card>& getHand() const { return hand; }
    std::string getName() const { return name; }
    bool getIsStanding() const { return isStanding; }
    void stand() { isStanding = true; }
    void setBet(int b) { bet = b; }
    int getBet() const { return bet; }

    virtual bool wantsHit() const = 0;
    virtual bool wantsDouble(const Card& dealerUpCard) const = 0;

    // Флип для конкретной карты - не константный метод
    void flipCard(int index) {
        if (index >= 0 && index < static_cast<int>(hand.size())) {
            hand[index].flip();
        }
    }

    void showHand(bool showAll = true) const {
        std::cout << name << ": ";
        for (size_t i = 0; i < hand.size(); ++i) {
            if (!showAll && i == 1) {
                std::cout << "?? ";
            }
            else {
                std::cout << hand[i] << " ";
            }
        }
        if (showAll) {
            std::cout << "(" << calculateScore() << ")";
        }
        std::cout << std::endl;
    }

    // Проверка на перебор (исключительная ситуация)
    void checkBust() const {
        if (calculateScore() > 21) {
            throw std::runtime_error(name + " перебрал!");
        }
    }

    // Проверка на блекджек
    bool hasBlackjack() const {
        return hand.size() == 2 && calculateScore() == 21;
    }

    // Проверка на 777
    bool hasTripleSeven() const {
        return Card::isTripleSeven(hand);
    }
};

// ============== КЛАСС ДИЛЕРА ==============

class Dealer : public Player {
public:
    Dealer() : Player("Дилер") {}

    bool wantsHit() const override {
        // Европейские правила: дилер берет на 16, стоит на 17
        int score = calculateScore();
        return score < 17;
    }

    bool wantsDouble(const Card& dealerUpCard) const override {
        // Дилер не может даблить
        return false;
    }

    // Специальный метод для показа карт дилера
    void showDealerHand(bool hideSecond = true) const {
        std::cout << name << ": ";
        for (size_t i = 0; i < hand.size(); ++i) {
            if (hideSecond && i == 1) {
                std::cout << "?? ";
            }
            else {
                std::cout << hand[i] << " ";
            }
        }
        std::cout << std::endl;
    }
};

// ============== КЛАСС ЧЕЛОВЕКА-ИГРОКА ==============

class HumanPlayer : public Player {
public:
    HumanPlayer(const std::string& name) : Player(name) {}

    bool wantsHit() const override {
        if (hasBlackjack() || hasTripleSeven() || isStanding) {
            return false;
        }

        char choice;
        std::cout << name << ", хотите взять карту? (1/2): ";
        std::cin >> choice;
        return choice == '1' || choice == '1';
    }

    bool wantsDouble(const Card& dealerUpCard) const override {
        // Дабл возможен только при первых двух картах
        if (hand.size() != 2 || bet <= 0) {
            return false;
        }

        std::cout << "У вас " << calculateScore() << " очков." << std::endl;
        std::cout << "Открытая карта дилера: " << dealerUpCard << std::endl;

        char choice;
        std::cout << name << ", хотите удвоить ставку? (1/2): ";
        std::cin >> choice;

        if (choice == '1' || choice == '1') {
            std::cout << "Ставка удвоена!" << std::endl;
            return true;
        }
        return false;
    }
};

// ============== КЛАСС ИГРЫ ==============

class Game {
private:
    std::unique_ptr<Deck> deck;
    std::unique_ptr<Dealer> dealer;
    std::unique_ptr<HumanPlayer> player;
    int playerMoney;

public:
    Game(const std::string& playerName = "Игрок")
        : playerMoney(1000) {
        // 4 колоды по 36 карт (вариант 777)
        deck = std::make_unique<Deck>(4, false);
        dealer = std::make_unique<Dealer>();
        player = std::make_unique<HumanPlayer>(playerName);
    }

    void playRound() {
        std::cout << "\n=== НАЧАЛО РАУНДА ===" << std::endl;

        // Ставка
        int bet;
        do {
            std::cout << "У вас: $" << playerMoney << std::endl;
            std::cout << "Ваша ставка: ";
            std::cin >> bet;
        } while (bet <= 0 || bet > playerMoney);

        player->setBet(bet);

        // Раздача карт
        dealer->clearHand();
        player->clearHand();

        player->addCard(deck->draw());
        dealer->addCard(deck->draw());
        player->addCard(deck->draw());
        dealer->addCard(deck->draw());

        // Скрываем вторую карту дилера
        dealer->flipCard(1);  // Используем новый метод

        std::cout << "\n--- Начальная раздача ---" << std::endl;
        player->showHand();
        dealer->showDealerHand(true);

        // Проверка на блекджек
        if (player->hasBlackjack()) {
            std::cout << "\nBLACKJACK!" << std::endl;
            resolveRound();
            return;
        }

        // Проверка на 777
        if (player->hasTripleSeven()) {
            std::cout << "\n777! Автовыигрыш!" << std::endl;
            playerMoney += bet * 3; // Выигрыш 3:1
            return;
        }

        // Ход игрока
        playerTurn();

        // Ход дилера
        if (!player->getIsStanding()) {
            dealerTurn();
        }

        // Определение победителя
        resolveRound();
    }

private:
    void playerTurn() {
        while (!player->getIsStanding()) {
            try {
                player->checkBust();

                // Предложение дабла
                if (player->getHand().size() == 2 &&
                    player->wantsDouble(dealer->getHand()[0])) {
                    player->setBet(player->getBet() * 2);
                    player->addCard(deck->draw());
                    player->showHand();
                    player->checkBust();
                    player->stand();
                    break;
                }

                // Предложение взять карту
                if (player->wantsHit()) {
                    player->addCard(deck->draw());
                    player->showHand();
                }
                else {
                    player->stand();
                }

            }
            catch (const std::runtime_error& e) {
                std::cout << e.what() << std::endl;
                player->stand();
                break;
            }
        }
    }

    void dealerTurn() {
        std::cout << "\n--- Ход дилера ---" << std::endl;
        dealer->flipCard(1); // Открываем скрытую карту
        dealer->showHand();

        while (dealer->wantsHit()) {
            dealer->addCard(deck->draw());
            dealer->showHand();

            try {
                dealer->checkBust();
            }
            catch (const std::runtime_error& e) {
                std::cout << e.what() << std::endl;
                break;
            }
        }
    }

    void resolveRound() {
        std::cout << "\n--- Результат ---" << std::endl;
        player->showHand();
        dealer->showHand();

        int playerScore = player->calculateScore();
        int dealerScore = dealer->calculateScore();

        // Проверка на перебор
        bool playerBust = playerScore > 21;
        bool dealerBust = dealerScore > 21;

        std::cout << "Счет игрока: " << playerScore << std::endl;
        std::cout << "Счет дилера: " << dealerScore << std::endl;

        // Определение победителя
        if (playerBust) {
            std::cout << "Игрок перебрал! Дилер выиграл." << std::endl;
            playerMoney -= player->getBet();
        }
        else if (dealerBust) {
            std::cout << "Дилер перебрал! Игрок выиграл." << std::endl;
            playerMoney += player->getBet();
        }
        else if (playerScore > dealerScore) {
            std::cout << "Игрок выиграл по очкам!" << std::endl;
            playerMoney += player->getBet();
        }
        else if (playerScore < dealerScore) {
            std::cout << "Дилер выиграл по очкам." << std::endl;
            playerMoney -= player->getBet();
        }
        else {
            std::cout << "Ничья!" << std::endl;
            // Деньги возвращаются
        }

        std::cout << "Ваш баланс: $" << playerMoney << std::endl;
    }

public:
    void start() {
        std::cout << "Добро пожаловать в Blackjack 777!" << std::endl;
        std::cout << "Европейские правила, 4 колоды по 36 карт" << std::endl;

        while (playerMoney > 0) {
            playRound();

            if (playerMoney <= 0) {
                std::cout << "Игра окончена! У вас закончились деньги." << std::endl;
                break;
            }

            char choice;
            std::cout << "\nПродолжить игру? (1/2): ";
            std::cin >> choice;

            if (choice != '1' && choice != '1') {
                break;
            }
        }

        std::cout << "Спасибо за игру! Ваш итоговый баланс: $" << playerMoney << std::endl;
    }
};


// Интерфейс для форматирования
class IFormattable {
public:
    virtual ~IFormattable() = default;
    virtual std::string format() const = 0;
};

// Функция для красивого вывода
void prettyPrint(const IFormattable& object) {
    std::cout << "=== Форматированный вывод ===" << std::endl;
    std::cout << object.format() << std::endl;
    std::cout << "=============================" << std::endl;
}

// Адаптер КЛАССА (наследование)
class DeckClassAdapter : public Deck, public IFormattable {
public:
    DeckClassAdapter(int deckCount = 1, bool use52 = false)
        : Deck(deckCount, use52) {
    }

    std::string format() const override {
        std::string result = "Колода карт:\n";
        result += "Количество карт: " + std::to_string(size()) + "\n";
        result += "Состав колоды:\n";

        // Подсчет карт по мастям
        int hearts = 0, diamonds = 0, clubs = 0, spades = 0;

        auto cards = getCards();  // Получаем копию
        for (const auto& card : cards) {
            switch (card.getSuit()) {
            case Suit::HEARTS: hearts++; break;
            case Suit::DIAMONDS: diamonds++; break;
            case Suit::CLUBS: clubs++; break;
            case Suit::SPADES: spades++; break;
            }
        }

        result += "  Червы: " + std::to_string(hearts) + "\n";
        result += "  Бубны: " + std::to_string(diamonds) + "\n";
        result += "  Трефы: " + std::to_string(clubs) + "\n";
        result += "  Пики: " + std::to_string(spades) + "\n";

        return result;
    }
};

// Адаптер ОБЪЕКТА (композиция)
class DeckObjectAdapter : public IFormattable {
private:
    const Deck& deck;

public:
    DeckObjectAdapter(const Deck& d) : deck(d) {}

    std::string format() const override {
        std::string result = "Адаптер объекта - Колода:\n";

        if (deck.isEmpty()) {
            result += "Колода пуста!\n";
        }
        else {
            // Показываем несколько верхних карт
            result += "Верхние 5 карт: ";

            auto topCards = deck.peekTopCards(5);
            for (const auto& card : topCards) {
                // Используем stringstream для преобразования карты в строку
                std::stringstream ss;
                ss << card << " ";
                result += ss.str();
            }
            result += "\n";

            result += "Всего карт: " + std::to_string(deck.size()) + "\n";
        }

        return result;
    }
};

// ============== ТОЧКА ВХОДА ==============

int main() {
    setlocale(LC_ALL, "Russian");
    // Тестирование адаптеров
    std::cout << "=== Тестирование паттерна Адаптер ===" << std::endl;

    // Адаптер класса
    DeckClassAdapter classAdapter(1, false);
    prettyPrint(classAdapter);

    // Адаптер объекта
    Deck deck(2, true);
    DeckObjectAdapter objectAdapter(deck);
    prettyPrint(objectAdapter);

    // Тестирование игры
    std::cout << "\n\n=== Запуск игры Blackjack 777 ===" << std::endl;
    Game game("Вася");
    game.start();

    return 0;
}