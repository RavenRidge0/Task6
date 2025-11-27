#include <iostream>
#include <coroutine>
#include <random>
#include <string>
#include <thread>
#include <chrono>

// --- Інфраструктура для C++20 Coroutines ---
// Це стандартний шаблон для створення сопрограми, яка нічого не повертає, але призупиняється
struct Task {
    struct promise_type {
        Task get_return_object() { return Task{ std::coroutine_handle<promise_type>::from_promise(*this) }; }
        std::suspend_always initial_suspend() { return {}; } // При створенні не запускаємо одразу
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { std::terminate(); }
        std::suspend_always yield_value(int) { return {}; } // Дозволяє co_yield
    };

    std::coroutine_handle<promise_type> handle;

    Task(std::coroutine_handle<promise_type> h) : handle(h) {}
    ~Task() { if (handle) handle.destroy(); }

    // Функція для відновлення роботи сопрограми
    bool resume() {
        if (!handle || handle.done()) return false;
        handle.resume();
        return !handle.done();
    }
};

// --- Стан гри ---
struct GameState {
    int num1;
    int num2;
    int limit; // Умова завершення гри
    bool gameOver = false;
};

// --- Логіка ходу (випадковий вибір) ---
void make_move(int playerId, GameState& state) {
    static std::mt19937 rng(std::random_device{}());

    // Вибираємо, яке число змінювати (0 - перше, 1 - друге)
    int targetIndex = std::uniform_int_distribution<>(0, 1)(rng);
    int* target = (targetIndex == 0) ? &state.num1 : &state.num2;

    // Визначаємо доступні ходи
    // 0: +1
    // 1: *2
    // 2: /3 (тільки якщо ділиться)
    std::vector<int> possibleMoves = { 0, 1 };
    if (*target % 3 == 0) {
        possibleMoves.push_back(2);
    }

    // Вибираємо дію
    int actionIndex = std::uniform_int_distribution<>(0, (int)possibleMoves.size() - 1)(rng);
    int action = possibleMoves[actionIndex];

    std::cout << "Гравець " << playerId << " обирає число " << *target;

    switch (action) {
    case 0:
        std::cout << " i додає 1.";
        *target += 1;
        break;
    case 1:
        std::cout << " i множить на 2.";
        *target *= 2;
        break;
    case 2:
        std::cout << " i дилить на 3.";
        *target /= 3;
        break;
    }
    std::cout << "\t--> Результат: [" << state.num1 << ", " << state.num2 << "]\n";
}

// --- Сама Сопрограма (Гравець) ---
Task player_coroutine(int id, GameState& state) {
    while (!state.gameOver) {
        // Перевірка умови перемоги перед ходом
        if (state.num1 + state.num2 >= state.limit) {
            state.gameOver = true;
            break;
        }

        make_move(id, state);

        // Перевірка після ходу
        if (state.num1 + state.num2 >= state.limit) {
            std::cout << "!!! Гравець " << id << " перемiг (сума >= " << state.limit << ") !!!\n";
            state.gameOver = true;
        }

        // Передаємо хід іншому (призупиняємо цю функцію)
        co_yield 0;
    }
}

int main() {
    // Для коректного виведення кирилиці в консоль
    std::system("chcp 1251 > nul");
    setlocale(LC_ALL, "Ukrainian");

    std::cout << "=== Старт гри двох сопрограм ===\n";

    // Початкові умови
    GameState game{ 5, 8, 100, false }; // Починаємо з чисел 5 і 8. Граємо до суми 100.
    std::cout << "Початковi числа: " << game.num1 << ", " << game.num2 << "\n";
    std::cout << "Цiль: сума чисел >= " << game.limit << "\n\n";

    // Створюємо дві сопрограми
    Task p1 = player_coroutine(1, game);
    Task p2 = player_coroutine(2, game);

    // Ігровий цикл (планувальник)
    while (!game.gameOver) {
        // Хід 1-го гравця
        std::cout << "[Хiд 1]: ";
        p1.resume();

        if (game.gameOver) break;

        std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Затримка для краси демо

        // Хід 2-го гравця
        std::cout << "[Хiд 2]: ";
        p2.resume();

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    std::cout << "\nГру завершено.\n";
    return 0;
}