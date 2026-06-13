#include <iostream>
#include <string>
#include <vector>
#include <ctime>


using namespace std;

// ТИПЫ СУБСИДИЙ
enum SubsidyType { FIXED, PERCENT, FULL };

// ========== ОШИБКА 1: ЛОГИЧЕСКАЯ ОШИБКА В СУБСИДИИ ==========
class Subsidy {
public:
    int id;
    SubsidyType type;
    double value;
    time_t validUntil;

    Subsidy(int i, SubsidyType t, double v, time_t until) {
        id = i; type = t; value = v; validUntil = until;
    }

    // ЛОГИЧЕСКАЯ ОШИБКА:
    // Процентная скидка должна уменьшать цену, но здесь УВЕЛИЧИВАЕТ
    // FixedDiscount может уйти в минус
    double apply(double originalCost) {
        if (type == PERCENT) {
            // ОШИБКА: должно быть * (1 - value/100), а не * (1 + value/100)
            return originalCost * (1 + value / 100);
        }

        if (type == FIXED) {
            // ОШИБКА: может стать отрицательной (не проверяется)
            return originalCost - value;
        }

        // ОШИБКА: FULL должен вернуть 0, но возвращает исходную цену
        return originalCost;
    }
};

// ========== ОШИБКА 2: ВЫХОД ЗА ГРАНИЦЫ МАССИВА ==========
struct MealOrder {
    int employeeId;
    string dishName;
    double price;
    time_t date;
};

class MealStorage {
private:
    MealOrder* _orders[3];  // Массив указателей только на 3 элемента
    int _count;

public:
    MealStorage() {
        _count = 0;
        for (int i = 0; i < 3; i++) {
            _orders[i] = nullptr;
        }
    }

    // ОШИБКА: выход за границы массива при добавлении 4-го заказа
    void addOrder(MealOrder* order) {
        // НЕТ проверки на _count >= 3
        _orders[_count] = order;
        _count++;
    }

    void showAll() {
        // ОШИБКА: i <= 3 вызывает выход за границу (должно быть i < 3)
        for (int i = 0; i <= 3; i++) {
            if (_orders[i] != nullptr) {
                cout << "  Заказ: " << _orders[i]->dishName
                    << " - " << _orders[i]->price << " руб" << endl;
            }
        }
    }
};

// ========== ОШИБКА 3: УТЕЧКА ПАМЯТИ ==========
class Employee {
public:
    int id;
    string name;
    double balance;

    // СТАТИЧЕСКИЙ ВЕКТОР - ПРИЧИНА УТЕЧКИ ПАМЯТИ
    // Каждый сотрудник добавляет сюда свои обеды, но вектор НИКОГДА НЕ ОЧИЩАЕТСЯ
    static vector<MealOrder*> allMealsHistory;

    // Вектор для "кеша" - тоже утечка
    vector<void*> cache;

    Employee(int i, string n, double b) {
        id = i; name = n; balance = b;
    }

    ~Employee() {
        // ДЕСТРУКТОР НЕ ОЧИЩАЕТ cache и не удаляет заказы из allMealsHistory
        // Это приводит к утечке памяти
    }

    void orderMeal(string dishName, double price) {
        MealOrder* order = new MealOrder();  // Выделяем память
        order->employeeId = id;
        order->dishName = dishName;
        order->price = price;
        order->date = time(nullptr);

        // УТЕЧКА: каждый заказ добавляется в статический вектор
        // Вектор растёт бесконечно, даже после удаления сотрудника
        allMealsHistory.push_back(order);

        // ЕЩЁ ОДНА УТЕЧКА: добавление в приватный вектор, который никогда не очищается
        cache.push_back((void*)order);
        cache.push_back((void*)new int(42));      // Бесполезные объекты
        cache.push_back((void*)new double(3.14)); // Ещё мусор
    }

    // Метод, который должен очищать, но НЕ ВЫЗЫВАЕТСЯ
    void clearCache() {
        // Этот метод никто не вызывает
        for (auto* ptr : cache) {
            // Даже если бы вызвали, нет способа определить тип для удаления
        }
        cache.clear();
    }
};

// Инициализация статического вектора
vector<MealOrder*> Employee::allMealsHistory;

// ========== КЛАСС КОМПАНИИ С ДЕМОНСТРАЦИЕЙ ВСЕХ ОШИБОК ==========
class Company {
private:
    vector<Employee*> _employees;

public:
    void addEmployee(Employee* emp) {
        _employees.push_back(emp);
    }

    // Демонстрация логической ошибки субсидии
    void demonstrateSubsidyBug() {
        cout << "\n=== ДЕМОНСТРАЦИЯ ЛОГИЧЕСКОЙ ОШИБКИ В СУБСИДИИ ===" << endl;

        time_t future = time(nullptr) + 30 * 24 * 3600;
        Subsidy* subsidy = new Subsidy(1, PERCENT, 20, future);
        double mealPrice = 500;

        double newPrice = subsidy->apply(mealPrice);

        cout << "Исходная цена обеда: " << mealPrice << " руб" << endl;
        cout << "Субсидия: скидка 20%" << endl;
        cout << "Ожидаемая цена: " << mealPrice * 0.8 << " руб" << endl;
        cout << "ФАКТИЧЕСКАЯ цена (из-за ошибки): " << newPrice << " руб" << endl;
        cout << "ОШИБКА: цена УВЕЛИЧИЛАСЬ вместо уменьшения!" << endl;

        delete subsidy;
    }

    // Демонстрация выхода за границы массива
    void demonstrateIndexOutOfRange() {
        cout << "\n=== ДЕМОНСТРАЦИЯ ВЫХОДА ЗА ГРАНИЦЫ МАССИВА ===" << endl;

        MealStorage* storage = new MealStorage();

        MealOrder* order1 = new MealOrder{ 1, "Борщ", 150, time(nullptr) };
        MealOrder* order2 = new MealOrder{ 1, "Котлета", 200, time(nullptr) };
        MealOrder* order3 = new MealOrder{ 1, "Компот", 80, time(nullptr) };

        storage->addOrder(order1);
        storage->addOrder(order2);
        storage->addOrder(order3);

        // Следующая строка вызовет ОШИБКУ - выход за границы массива (максимум 3 элемента)
        cout << "Попытка добавить 4-й заказ..." << endl;
        MealOrder* order4 = new MealOrder{ 1, "Салат", 120, time(nullptr) };
        storage->addOrder(order4);  // ЗДЕСЬ БУДЕТ ВЫХОД ЗА ГРАНИЦЫ

        storage->showAll();  // Здесь тоже выход за границы

        delete storage;
    }

    // Демонстрация утечки памяти
    void demonstrateMemoryLeak() {
        cout << "\n=== ДЕМОНСТРАЦИЯ УТЕЧКИ ПАМЯТИ ===" << endl;

        cout << "Размер истории до создания объектов: "
            << Employee::allMealsHistory.size() << endl;

        // Создаём 1000 сотрудников, каждый заказывает обеды
        for (int i = 0; i < 1000; i++) {
            Employee* emp = new Employee(i, "Сотрудник_" + to_string(i), 5000);

            for (int j = 0; j < 10; j++) {
                emp->orderMeal("Блюдо_" + to_string(j), 100 + j);
            }

            // Сотрудники НЕ удаляются, объекты остаются в памяти
            addEmployee(emp);
        }

        cout << "Размер истории ПОСЛЕ создания 1000 сотрудников: "
            << Employee::allMealsHistory.size() << endl;
        cout << "ОШИБКА: Статический вектор allMealsHistory БЕСКОНЕЧНО РАСТЁТ" << endl;

        // Попытка "удалить" сотрудников - НЕ освобождает память из вектора
        for (auto* emp : _employees) {
            // !!! ВАЖНО: деструктор Employee НЕ удаляет заказы из allMealsHistory
            delete emp;
        }
        _employees.clear();

        cout << "Размер истории ПОСЛЕ удаления сотрудников: "
            << Employee::allMealsHistory.size() << endl;
        cout << "УТЕЧКА: История обедов осталась в статическом векторе!" << endl;
        cout << "Каждый MealOrder занимает память, и она НЕ ОСВОБОЖДЕНА" << endl;
    }

    // Демонстрация дополнительной утечки (не удалённый объект)
    void demonstrateAdditionalLeak() {
        cout << "\n=== ДОПОЛНИТЕЛЬНАЯ УТЕЧКА ПАМЯТИ ===" << endl;

        // Объект создаётся, но НИКОГДА НЕ УДАЛЯЕТСЯ
        Subsidy* leakedSubsidy = new Subsidy(99, FULL, 0, time(nullptr) + 365);

        cout << "Создан объект Subsidy, но delete НЕ ВЫЗВАН!" << endl;
        cout << "Память под объект утекла" << endl;

        // leakedSubsidy никогда не удаляется
    }

    // Запуск демонстрации всех ошибок
    void runAllBugs() {
        cout << "========== ДЕМОНСТРАЦИЯ ОШИБОК В СИСТЕМЕ КОРПОРАТИВНОГО ПИТАНИЯ ==========" << endl;

        demonstrateSubsidyBug();

        // Обработка исключения для выхода за границы
        try {
            demonstrateIndexOutOfRange();
        }
        catch (...) {
            cout << "\n[ОШИБКА] Выход за границы массива!" << endl;
        }

        demonstrateMemoryLeak();
        demonstrateAdditionalLeak();

        cout << "\n========== ИТОГИ ==========" << endl;
        cout << "1. Логическая ошибка: субсидия УВЕЛИЧИВАЕТ цену" << endl;
        cout << "2. Выход за границы: массив на 3 элемента, добавление 4-го" << endl;
        cout << "3. Утечка памяти: статический вектор + объекты не удаляются" << endl;
        cout << "4. Доп. утечка: создан объект Subsidy без delete" << endl;
    }
};

// ========== ТОЧКА ВХОДА ==========
int main() {
    setlocale(LC_ALL, "RU");

    Company* company = new Company();  // Тоже утечка! Не удаляется
    company->runAllBugs();

    cout << "\nНажмите Enter для выхода...";
    cin.get();

    // !!! ВАЖНО: company НЕ УДАЛЯЕТСЯ - ещё одна утечка памяти
    // delete company;  // Этой строки нет!

    return 0;
}