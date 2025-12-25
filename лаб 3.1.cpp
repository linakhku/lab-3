#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>
#include <locale>
#include <iomanip>
#include <sstream>

using namespace std;

// ============================ Исключения ============================
class BankException : public runtime_error {
public:
    explicit BankException(const string& message)
        : runtime_error(message) {}
};

class NegativeDepositException : public BankException {
public:
    NegativeDepositException()
        : BankException("Ошибка: сумма вклада не может быть отрицательной") {}
};

class EmptyNameException : public BankException {
public:
    EmptyNameException()
        : BankException("Ошибка: имя вкладчика не может быть пустым") {}
};

class InvalidLoyaltyLevelException : public BankException {
public:
    InvalidLoyaltyLevelException()
        : BankException("Ошибка: уровень лояльности должен быть от 1 до 3") {}
};

class InvalidBonusException : public BankException {
public:
    InvalidBonusException()
        : BankException("Ошибка: бонус не может быть отрицательным") {}
};

class InvalidPercentageException : public BankException {
public:
    InvalidPercentageException()
        : BankException("Ошибка: процент бонуса должен быть от 0 до 100") {}
};

// ============================ Интерфейс стратегии бонуса ============================
class IBonusStrategy {
public:
    virtual double calculateBonus(double deposit) const = 0;
    virtual ~IBonusStrategy() = default;
    virtual unique_ptr<IBonusStrategy> clone() const = 0;
};

// ============================ Конкретные стратегии ============================
class NoBonusStrategy : public IBonusStrategy {
public:
    double calculateBonus(double deposit) const override {
        return 0.0;
    }

    unique_ptr<IBonusStrategy> clone() const override {
        return make_unique<NoBonusStrategy>(*this);
    }
};

class FixedBonusStrategy : public IBonusStrategy {
private:
    double fixedAmount;

    // Проверка фиксированного бонуса
    void validateBonus(double amount) {
        if (amount < 0) throw InvalidBonusException();
    }

public:
    explicit FixedBonusStrategy(double amount) : fixedAmount(amount) {
        validateBonus(amount);
    }

    double calculateBonus(double deposit) const override {
        return fixedAmount;
    }

    unique_ptr<IBonusStrategy> clone() const override {
        return make_unique<FixedBonusStrategy>(*this);
    }

    double getFixedAmount() const { return fixedAmount; }
};

class PercentageBonusStrategy : public IBonusStrategy {
private:
    double percentage;

    // Проверка процента бонуса
    void validatePercentage(double percent) {
        if (percent < 0) throw InvalidPercentageException();
        if (percent > 100) throw InvalidPercentageException();
    }

public:
    explicit PercentageBonusStrategy(double percent) : percentage(percent) {
        validatePercentage(percent);
    }

    double calculateBonus(double deposit) const override {
        return deposit * (percentage / 100.0);
    }

    unique_ptr<IBonusStrategy> clone() const override {
        return make_unique<PercentageBonusStrategy>(*this);
    }

    double getPercentage() const { return percentage; }
};

// ============================ Базовый класс Вкладчик ============================
class Investor {
protected:
    string name;
    double depositAmount;
    unique_ptr<IBonusStrategy> bonusStrategy;

    // Проверка имени
    void validateName(const string& investorName) {
        if (investorName.empty()) throw EmptyNameException();
    }

    // Проверка суммы вклада
    void validateDeposit(double deposit) {
        if (deposit < 0) throw NegativeDepositException();
        if (deposit > 1000000) throw BankException("Извините, размер вклада не больше миллиона рублей!");
    }

public:
    Investor(const string& investorName, double deposit,
        unique_ptr<IBonusStrategy> strategy)
        : name(investorName), depositAmount(deposit),
        bonusStrategy(move(strategy)) {
        validateName(investorName);
        validateDeposit(deposit);
    }

    Investor(const Investor& other)
        : name(other.name), depositAmount(other.depositAmount),
        bonusStrategy(other.bonusStrategy ? other.bonusStrategy->clone() : nullptr) {}

    Investor& operator=(const Investor& other) {
        if (this != &other) {
            name = other.name;
            depositAmount = other.depositAmount;
            bonusStrategy = other.bonusStrategy ? other.bonusStrategy->clone() : nullptr;
        }
        return *this;
    }

    virtual ~Investor() = default;

    virtual double getTotalDeposit() const {
        return depositAmount + (bonusStrategy ? bonusStrategy->calculateBonus(depositAmount) : 0);
    }

    virtual void displayInfo() const {
        double bonus = bonusStrategy ? bonusStrategy->calculateBonus(depositAmount) : 0;
        cout << "Вкладчик: " << name
            << "\nСумма вклада: " << fixed << setprecision(2) << depositAmount
            << " рублей\nБонус: " << bonus << " рублей"
            << "\nИтоговая сумма: " << getTotalDeposit() << " рублей" << endl;
    }

    const string& getName() const { return name; }
    double getBaseDeposit() const { return depositAmount; }

    void setBonusStrategy(unique_ptr<IBonusStrategy> newStrategy) {
        bonusStrategy = move(newStrategy);
    }

    // Метод для получения информации в виде строки
    virtual string getInvestorInfo() const {
        stringstream info;
        info << fixed << setprecision(2);
        double bonus = bonusStrategy ? bonusStrategy->calculateBonus(depositAmount) : 0;
        info << "Вкладчик: " << name << endl;
        info << "Размер вклада: " << depositAmount << " рублей" << endl;
        info << "Бонус: " << bonus << " рублей" << endl;
        info << "Итоговая сумма: " << getTotalDeposit() << " рублей";
        return info.str();
    }
};

// ============================ Производный класс с дополнительной логикой ============================
class VIPInvestor : public Investor {
private:
    int loyaltyLevel;

    // Проверка уровня лояльности
    void validateLoyaltyLevel(int level) {
        if (level < 1 || level > 3) throw InvalidLoyaltyLevelException();
    }

public:
    VIPInvestor(const string& investorName, double deposit,
        unique_ptr<IBonusStrategy> strategy, int level)
        : Investor(investorName, deposit, move(strategy)), loyaltyLevel(level) {
        validateLoyaltyLevel(level);
    }

    double getTotalDeposit() const override {
        double baseTotal = Investor::getTotalDeposit();
        double multiplier = 1.0 + (loyaltyLevel * 0.05);
        return baseTotal * multiplier;
    }

    void displayInfo() const override {
        Investor::displayInfo();
        cout << "Уровень лояльности: " << loyaltyLevel
            << "\nИтог с учетом VIP-статуса: " << fixed << setprecision(2)
            << getTotalDeposit() << " рублей" << endl;
    }

    string getInvestorInfo() const override {
        stringstream info;
        info << fixed << setprecision(2);
        double baseBonus = bonusStrategy ? bonusStrategy->calculateBonus(depositAmount) : 0;
        double vipMultiplier = loyaltyLevel * 0.05;
        double vipBonus = getTotalDeposit() - (depositAmount + baseBonus);

        info << "VIP Вкладчик: " << name << endl;
        info << "Размер вклада: " << depositAmount << " рублей" << endl;
        info << "Базовый бонус: " << baseBonus << " рублей" << endl;
        info << "Уровень лояльности: " << loyaltyLevel << " (доп. " << (vipMultiplier * 100) << "%)" << endl;
        info << "VIP бонус: " << vipBonus << " рублей" << endl;
        info << "Итоговая сумма: " << getTotalDeposit() << " рублей";
        return info.str();
    }

    int getLoyaltyLevel() const { return loyaltyLevel; }
};

// ============================ Класс Банк ============================
class BankSystem {
private:
    vector<unique_ptr<Investor>> investors;
    string bankName;

public:
    BankSystem(const string& name) : bankName(name) {}

    void addInvestor(unique_ptr<Investor> investor) {
        if (!investor) {
            throw BankException("Попытка добавить пустого вкладчика");
        }
        investors.push_back(move(investor));
    }

    double getTotalDeposits() const {
        double total = 0.0;
        for (const auto& investor : investors) {
            total += investor->getTotalDeposit();
        }
        return total;
    }

    void displayAllInvestors() const {
        cout << "\n=== Банк: " << bankName << " ===" << endl;
        cout << "=== Список всех вкладчиков ===" << endl;
        for (size_t i = 0; i < investors.size(); ++i) {
            cout << "\n[" << i + 1 << "] ";
            investors[i]->displayInfo();
            cout << "------------------------" << endl;
        }
    }

    void displayInvestorsInfo() const {
        cout << "\n=== Подробная информация о вкладчиках ===" << endl;
        for (size_t i = 0; i < investors.size(); ++i) {
            cout << "\n[" << i + 1 << "]\n" << investors[i]->getInvestorInfo() << endl;
        }
    }

    size_t getInvestorCount() const {
        return investors.size();
    }

    string getBankInfo() const {
        stringstream info;
        info << fixed << setprecision(2);
        info << "Название банка: " << bankName << endl;
        info << "Количество вкладчиков: " << getInvestorCount() << endl;
        info << "Общая сумма вкладов (с учетом бонусов): " << getTotalDeposits() << " рублей";
        return info.str();
    }
};

// ============================ Главная функция ============================
int main() {
    setlocale(LC_ALL, "Russian");

    try {
        // Создаем банк
        BankSystem bank("Сбербанк");

        // Демонстрация различных вариантов - здесь можно менять параметры для тестирования

        // Вариант 1: Обычный вкладчик с фиксированным бонусом
        bank.addInvestor(make_unique<Investor>(
            "Иван Иванов",
            -50000.0,  // Можно менять сумму
            make_unique<FixedBonusStrategy>(1000.0)  // Можно менять бонус
        ));

        // Вариант 2: Обычный вкладчик с процентным бонусом
        bank.addInvestor(make_unique<Investor>(
            "Петр Петров",
            100000.0,  // Можно менять сумму
            make_unique<PercentageBonusStrategy>(5.0)  // Можно менять процент
        ));

        // Вариант 3: VIP вкладчик
        bank.addInvestor(make_unique<VIPInvestor>(
            "Анна Сидорова",
            200000.0,  // Можно менять сумму
            make_unique<PercentageBonusStrategy>(7.0),  // Можно менять процент
            2  // Можно менять уровень лояльности (1, 2 или 3)
        ));

        // Вариант 4: Вкладчик без бонуса
        bank.addInvestor(make_unique<Investor>(
            "Мария Кузнецова",
            75000.0,  // Можно менять сумму
            make_unique<NoBonusStrategy>()
        ));

        // Отображаем всех вкладчиков
        bank.displayAllInvestors();

        // Выводим подробную информацию
        bank.displayInvestorsInfo();

        // Выводим общую информацию о банке
        cout << "\n=== Итоговая информация ===" << endl;
        cout << bank.getBankInfo() << endl;

    

    }
    catch (const exception& ex) {
        // Вывод ошибки, если данные некорректны
        cout << "Ошибка: " << ex.what() << endl;
        return 1;
    }

    return 0;
}