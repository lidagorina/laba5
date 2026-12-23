// Лабораторная работа №5. Вариант 1. Хищник-жертва
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include "animals.h"
using namespace std;

const size_t MAX_ANIMALS = 10000;   // защита от слишком большого числа зверей

//простая фабрика. одна функция с if, знает про все подвиды 
// Создать хищника нужного подвида: 0 - волк, 1 - тигр, 2 - медведь
Animal* createPredator(int type, int x, int y, int d, int k) {
    if (type == 1) return new Tiger(x, y, d, k);
    if (type == 2) return new Bear(x, y, d, k);
    return new Wolf(x, y, d, k);
}

// Прочитать с клавиатуры целое число от minValue до maxValue
int readNumber(string text, int minValue, int maxValue) {
    int value;
    while (true) {
        cout << text << " (" << minValue << ".." << maxValue << "): ";
        if (cin >> value && value >= minValue && value <= maxValue) {
            return value;
        }
        if (cin.eof()) {
            cout << "\nВвод закончился\n";
            exit(1);
        }
        cout << "Ошибка ввода, попробуйте ещё раз\n";
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

// Удалить всех зверей и освободить память
void clearAnimals(vector<Animal*>& animals) {
    for (size_t i = 0; i < animals.size(); i++) {
        delete animals[i];
    }
    animals.clear();
}

// Убрать из массива погибших зверей
void removeDead(vector<Animal*>& animals) {
    vector<Animal*> living;
    for (size_t i = 0; i < animals.size(); i++) {
        if (animals[i]->isAlive()) {
            living.push_back(animals[i]);
        } else {
            delete animals[i];
        }
    }
    animals = living;
}

// Прочитать начальные данные из файла
bool loadFromFile(string fileName, int& N, int& M, int& T, vector<Animal*>& animals) {
    ifstream fin(fileName);
    if (!fin) {
        cout << "Не удалось открыть файл " << fileName << endl;
        return false;
    }

    int R, W;
    if (!(fin >> N >> M >> T >> R >> W)
        || N < 1 || M < 1 || T < 0 || R < 0 || W < 0) {
        cout << "Ошибка в первых двух строках файла\n";
        return false;
    }

    string line;
    getline(fin, line);     // дочитать конец второй строки

    for (int i = 0; i < R + W; i++) {
        int x, y, d, k;
        int type = 0;       // подвид хищника, если не указан - волк
        getline(fin, line);
        stringstream ss(line);

        if (!(ss >> x >> y >> d >> k) || x < 0 || x >= N || y < 0 || y >= M
            || d < 0 || d > 3 || k < 1) { //по очереди читает из строки 4 числа
            cout << "Ошибка в описании зверя номер " << i + 1 << endl;
            return false;
        }
        ss >> type;         // пятое число необязательное

        if (i < R) { //первые строки жертвы, а остальные хищники
            animals.push_back(new Prey(x, y, d, k));
        } else {
            animals.push_back(createPredator(type, x, y, d, k));
        }
    }
    return true;
}

// Доп. задание 1: случайные звери. Они записываются в файл
void generateFile(string fileName) {
    int N = readNumber("Ширина поля N", 1, 30);
    int M = readNumber("Высота поля M", 1, 30);
    int T = readNumber("Количество ходов T", 0, 100);
    int R = readNumber("Количество жертв", 0, 50);
    int W = readNumber("Количество хищников", 0, 50);

    ofstream fout(fileName);
    fout << N << " " << M << " " << T << endl;
    fout << R << " " << W << endl;
    for (int i = 0; i < R + W; i++) {
        fout << rand() % N << " " << rand() % M << " "
             << rand() % 4 << " " << rand() % 5 + 1;
        if (i >= R) {
            fout << " " << rand() % 3;      // подвид хищника
        }
        fout << endl;
    }
    cout << "Начальные данные записаны в файл " << fileName << endl;
}

// Доп. задание 2: нарисовать поле псевдографикой
void drawField(string title, const vector<Animal*>& animals, int N, int M) {
    const string symbols = "RWTB";      // заяц, волк, тигр, медведь

    // собираем текст каждой клетки, например "R2W1"
    vector<vector<string>> cells((size_t)M, vector<string>((size_t)N));
    size_t width = 2;
    for (int y = 0; y < M; y++) {
        for (int x = 0; x < N; x++) {
            string& cell = cells[(size_t)y][(size_t)x];     // текущая клетка
            for (size_t s = 0; s < symbols.size(); s++) {
                int count = 0;
                for (size_t i = 0; i < animals.size(); i++) {
                    if (animals[i]->getX() == x && animals[i]->getY() == y
                        && animals[i]->getSymbol() == symbols[s]) {
                        count++;
                    }
                }
                if (count > 0) {
                    cell += symbols[s] + to_string(count);
                }
            }
            if (cell.size() > width) width = cell.size();
        }
    }

    string border = "+";
    for (int x = 0; x < N; x++) {
        border += string(width, '-') + "+";
    }

    cout << title << endl << border << endl;
    for (int y = 0; y < M; y++) {
        cout << "|";
        for (int x = 0; x < N; x++) {
            string& cell = cells[(size_t)y][(size_t)x];
            cout << cell << string(width - cell.size(), ' ') << "|";
        }
        cout << endl << border << endl;
    }
}

// Один ход: пять этапов
void makeTurn(vector<Animal*>& animals, int N, int M, bool show) {
    // 1. Движение
    for (size_t i = 0; i < animals.size(); i++) {
        animals[i]->move(N, M);
    }
    if (show) drawField("1) Движение", animals, N, M);

    // 2. Питание
    for (size_t i = 0; i < animals.size(); i++) {
        if (animals[i]->isAlive()) {
            animals[i]->eat(animals);
        }
    }
    removeDead(animals);
    if (show) drawField("2) Питание", animals, N, M);

    // 3. Старение
    for (size_t i = 0; i < animals.size(); i++) {
        animals[i]->growOld();
    }
    if (show) drawField("3) Старение (возраст всех +1)", animals, N, M);

    // 4. Размножение. Размер запоминаем заранее, чтобы не трогать новорождённых
    size_t oldSize = animals.size();
    for (size_t i = 0; i < oldSize; i++) {
        Animal* child = animals[i]->reproduce();
        if (child != nullptr) {
            animals.push_back(child);
        }
    }
    if (show) drawField("4) Размножение", animals, N, M);

    // 5. Вымирание
    for (size_t i = 0; i < animals.size(); i++) {
        animals[i]->dieOfAge();
    }
    removeDead(animals);
    if (show) drawField("5) Вымирание", animals, N, M);
}

// Итоговое поле в формате из задания
string makeResult(const vector<Animal*>& animals, int N, int M) {
    string result;
    for (int y = 0; y < M; y++) {
        for (int x = 0; x < N; x++) {
            int prey = 0, predators = 0;
            for (size_t i = 0; i < animals.size(); i++) {
                if (animals[i]->getX() == x && animals[i]->getY() == y) {
                    if (animals[i]->isPredator()) predators++;
                    else prey++;
                }
            }
            if (predators > 0) result += "-" + to_string(predators);
            else if (prey > 0) result += to_string(prey);
            else result += "*";
        }
        result += "\n";
    }
    return result;
}

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");     // русские буквы в консоли Windows
#endif
    srand((unsigned int)time(nullptr));

    cout << "      Хищник - жертва\n";
    cout << "1 - взять зверей из файла input.txt\n";
    cout << "2 - создать случайных зверей\n";
    int mode = readNumber("Режим", 1, 2);

    string fileName = "input.txt";
    if (mode == 2) {
        fileName = "random_input.txt";
        generateFile(fileName);
    }

    int N, M, T;
    vector<Animal*> animals;    // массив указателей на базовый класс
    if (!loadFromFile(fileName, N, M, T, animals)) {
        clearAnimals(animals);
        return 1;
    }

    bool show = readNumber("Показывать каждый этап? 1 - да, 0 - нет", 0, 1) == 1;
    if (show) {
        cout << "\nR - заяц, W - волк, T - тигр, B - медведь, число - количество\n";
        drawField("Начальное поле", animals, N, M);
    }

    for (int turn = 1; turn <= T; turn++) {
        cout << "\n. Ход " << turn << "    \n";
        makeTurn(animals, N, M, show);
        if (animals.size() > MAX_ANIMALS) {
            cout << "Зверей стало слишком много, остановка на ходу "
                 << turn << endl;
            break;
        }
    }

    string result = makeResult(animals, N, M);
    cout << "\nРезультат:\n" << result;

    ofstream fout("output.txt");
    fout << result;
    cout << "Результат записан в файл output.txt\n";

    clearAnimals(animals);
    return 0;
}
