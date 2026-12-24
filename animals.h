#ifndef ANIMALS_H
#define ANIMALS_H

#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
using namespace std;

const int PREY_MAX_AGE = 10;
const int PREDATOR_MAX_AGE = 15;

class Animal {
protected:
    int x, y;
    int d;          // направление: 0 - вверх, 1 - вправо, 2 - вниз, 3 - влево
    int k;          // раз в k ходов зверь поворачивает
    int age;
    int satiety;
    int steps;
    bool alive;

    void moveBy(int step, int N, int M) {
        if (d == 0) y = y - step;
        if (d == 1) x = x + step;
        if (d == 2) y = y + step;
        if (d == 3) x = x - step;

        // поле замкнуто: вышли за край - появляемся с другой стороны
        x = (x % N + N) % N;
        y = (y % M + M) % M;

        steps++;
        if (steps % k == 0) {
            d = (d + 1) % 4;    // поворот по часовой стрелке
        }
    }

public:
    Animal(int x0, int y0, int d0, int k0) {
        x = x0;
        y = y0;
        d = d0;
        k = k0;
        age = 0;
        satiety = 0;
        steps = 0;
        alive = true;
    }

    // виртуальный деструктор: нужен для delete через Animal*
    virtual ~Animal() {}

    // Чисто виртуальные методы: каждый наследник пишет их сам
    virtual void move(int N, int M) = 0;                 // этап 1
    virtual void eat(vector<Animal*>& animals) = 0;      // этап 2
    virtual void growOld() = 0;                          // этап 3
    virtual Animal* reproduce() = 0;                     // этап 4
    virtual void dieOfAge() = 0;                         // этап 5

    virtual bool isPredator() const = 0;
    virtual string getName() const = 0;
    virtual char getSymbol() const = 0;

    int getX() const { return x; }
    int getY() const { return y; }
    bool isAlive() const { return alive; }
    void kill() { alive = false; }
};

class Prey : public Animal {
public:
    Prey(int x0, int y0, int d0, int k0) : Animal(x0, y0, d0, k0) {}

    void move(int N, int M) override { moveBy(1, N, M); }

    void eat(vector<Animal*>&) override {} 

    void growOld() override { age++; }

    Animal* reproduce() override {
        if (age == 5 || age == 10) {
            return new Prey(x, y, d, k);
        }
        return nullptr;
    }

    void dieOfAge() override {
        if (age >= PREY_MAX_AGE) kill();
    }

    bool isPredator() const override { return false; }
    string getName() const override { return "Заяц"; }
    char getSymbol() const override { return 'R'; }
};

// Фабричный метод: Predator решает, когда родить, подвид в createChild() - кого
class Predator : public Animal {
protected:
    virtual Animal* createChild() = 0;

public:
    Predator(int x0, int y0, int d0, int k0) : Animal(x0, y0, d0, k0) {}

    void move(int N, int M) override { moveBy(2, N, M); }

    void eat(vector<Animal*>& animals) override {
        // 1) драка с хищником другого подвида, сытость не растёт
        for (size_t i = 0; i < animals.size(); i++) {
            Animal* other = animals[i];
            if (other->isAlive() && other->isPredator()
                && other->getX() == x && other->getY() == y
                && other->getSymbol() != getSymbol()) {
                if (rand() % 2 == 0) {      // вероятность 50%
                    other->kill();
                    cout << "  " << getName() << " убил хищника другого подвида ("
                         << other->getName() << ") в клетке ("
                         << x << "," << y << ")\n";
                }
            }
        }

        // 2) съедаем всех жертв в своей клетке
        for (size_t i = 0; i < animals.size(); i++) {
            Animal* other = animals[i];
            if (other->isAlive() && !other->isPredator()
                && other->getX() == x && other->getY() == y) {
                other->kill();
                satiety++;
                cout << "  " << getName() << " съел жертву (" << other->getName()
                     << ") в клетке (" << x << "," << y << ")\n";
            }
        }
    }

    void growOld() override { age++; }

    Animal* reproduce() override {
        if (satiety >= 2) {
            satiety = satiety - 2;
            return createChild();
        }
        return nullptr;
    }

    void dieOfAge() override {
        if (age >= PREDATOR_MAX_AGE) kill();
    }

    bool isPredator() const override { return true; }
};


class Wolf : public Predator {
protected:
    Animal* createChild() override { return new Wolf(x, y, d, k); }
public:
    Wolf(int x0, int y0, int d0, int k0) : Predator(x0, y0, d0, k0) {}
    string getName() const override { return "Волк"; }
    char getSymbol() const override { return 'W'; }
};


class Tiger : public Predator {
protected:
    Animal* createChild() override { return new Tiger(x, y, d, k); }
public:
    Tiger(int x0, int y0, int d0, int k0) : Predator(x0, y0, d0, k0) {}
    string getName() const override { return "Тигр"; }
    char getSymbol() const override { return 'T'; }
};


class Bear : public Predator {
protected:
    Animal* createChild() override { return new Bear(x, y, d, k); }
public:
    Bear(int x0, int y0, int d0, int k0) : Predator(x0, y0, d0, k0) {}
    string getName() const override { return "Медведь"; }
    char getSymbol() const override { return 'B'; }
};

#endif
