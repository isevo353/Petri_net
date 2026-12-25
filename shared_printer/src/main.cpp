#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

struct Arc {
    std::string placeId;
    int weight;
};

struct Transition {
    std::string id;
    std::string label;
    std::vector<Arc> inputs;
    std::vector<Arc> outputs;
};

class PetriNet {
public:
    void addPlace(const std::string& id, const std::string& label, int initialMarking) {
        if (id.empty() || initialMarking < 0 || places_.count(id) != 0) {
            throw std::invalid_argument("Некорректная или повторная позиция: " + id);
        }
        places_.emplace(id, label);
        marking_.emplace(id, initialMarking);
    }

    void addTransition(Transition transition) {
        if (transition.id.empty() || transitionIndex_.count(transition.id) != 0) {
            throw std::invalid_argument("Некорректный или повторный переход: " +
                                        transition.id);
        }
        validateArcs(transition.inputs);
        validateArcs(transition.outputs);
        transitions_.push_back(std::move(transition));
        transitionIndex_[transitions_.back().id] = transitions_.size() - 1;
    }

    bool isEnabled(const std::string& transitionId) const {
        const auto index = transitionIndex_.find(transitionId);
        if (index == transitionIndex_.end()) {
            return false;
        }

        const Transition& transition = transitions_[index->second];
        return std::all_of(transition.inputs.begin(), transition.inputs.end(),
                           [this](const Arc& arc) {
                               return marking_.at(arc.placeId) >= arc.weight;
                           });
    }

    bool fire(const std::string& transitionId) {
        if (!isEnabled(transitionId)) {
            return false;
        }

        const Transition& transition = transitions_[transitionIndex_.at(transitionId)];
        for (const Arc& arc : transition.inputs) {
            marking_.at(arc.placeId) -= arc.weight;
        }
        for (const Arc& arc : transition.outputs) {
            marking_.at(arc.placeId) += arc.weight;
        }

        std::cout << "[СРАБОТАЛ " << transition.id << "] " << transition.label << '\n';
        return true;
    }

    int getMarking(const std::string& placeId) const {
        return marking_.at(placeId);
    }

    void printMarking(const std::string& header) const {
        std::cout << "\n--- " << header << " ---\n";
        std::vector<std::string> ids;
        ids.reserve(places_.size());
        for (const auto& place : places_) {
            ids.push_back(place.first);
        }
        std::sort(ids.begin(), ids.end());

        for (const std::string& id : ids) {
            std::cout << "  " << std::setw(3) << id << " (" << places_.at(id)
                      << "): " << marking_.at(id) << '\n';
        }
    }

private:
    void validateArcs(const std::vector<Arc>& arcs) const {
        for (const Arc& arc : arcs) {
            if (places_.count(arc.placeId) == 0 || arc.weight <= 0) {
                throw std::invalid_argument("Некорректная дуга для позиции: " +
                                            arc.placeId);
            }
        }
    }

    std::unordered_map<std::string, std::string> places_;
    std::unordered_map<std::string, int> marking_;
    std::vector<Transition> transitions_;
    std::unordered_map<std::string, std::size_t> transitionIndex_;
};

PetriNet buildSharedPrinterPetriNet(int queueCapacity = 2,
                                    int initialPaper = 3,
                                    int refillAmount = 2) {
    if (queueCapacity <= 0 || initialPaper < 0 || refillAmount <= 0) {
        throw std::invalid_argument("Ёмкость очереди и пополнение должны быть положительными, "
                                    "а запас бумаги — неотрицательным");
    }

    PetriNet net;
    net.addPlace("P1", "ПК-1 готовит документ", 1);
    net.addPlace("P2", "ПК-2 готовит документ", 1);
    net.addPlace("P3", "Свободные места в очереди", queueCapacity);
    net.addPlace("P4", "Задания в очереди печати", 0);
    net.addPlace("P5", "Принтер свободен", 1);
    net.addPlace("P6", "Идёт печать задания", 0);
    net.addPlace("P7", "Остановка печати (нет бумаги)", 0);
    net.addPlace("P8", "Бумага в лотке", initialPaper);

    net.addTransition({"T1", "ПК-1 помещает задание в очередь",
                       {{"P1", 1}, {"P3", 1}}, {{"P1", 1}, {"P4", 1}}});
    net.addTransition({"T2", "ПК-2 помещает задание в очередь",
                       {{"P2", 1}, {"P3", 1}}, {{"P2", 1}, {"P4", 1}}});
    net.addTransition({"T3", "Принтер берёт задание и начинает печать",
                       {{"P4", 1}, {"P5", 1}, {"P8", 1}}, {{"P6", 1}}});
    net.addTransition({"T4", "Завершение печати, освобождение принтера и слота",
                       {{"P6", 1}}, {{"P5", 1}, {"P3", 1}}});
    net.addTransition({"T5", "Закончилась бумага во время печати, остановка",
                       {{"P6", 1}}, {{"P7", 1}}});
    net.addTransition({"T6", "Оператор пополнил лоток, печать возобновлена",
                       {{"P7", 1}}, {{"P6", 1}, {"P8", refillAmount}}});
    return net;
}

void fireOrThrow(PetriNet& net, const std::string& transitionId) {
    if (!net.fire(transitionId)) {
        throw std::logic_error("Переход недоступен: " + transitionId);
    }
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    try {
        PetriNet net = buildSharedPrinterPetriNet(2, 1, 2);
        net.printMarking("Начальная разметка M0");

        fireOrThrow(net, "T1");
        fireOrThrow(net, "T2");
        net.printMarking("Очередь заполнена (2/2)");
        std::cout << "\nРазрешён ли T1 при полной очереди? "
                  << (net.isEnabled("T1") ? "Да" : "Нет (ожидание)") << '\n';

        fireOrThrow(net, "T3");
        net.printMarking("Начата печать 1-го задания");
        fireOrThrow(net, "T5");
        net.printMarking("Печать остановлена (нет бумаги)");
        fireOrThrow(net, "T6");
        fireOrThrow(net, "T4");
        net.printMarking("1-е задание напечатано, освободился слот");

        fireOrThrow(net, "T1");
        fireOrThrow(net, "T3");
        fireOrThrow(net, "T4");
        fireOrThrow(net, "T3");
        fireOrThrow(net, "T4");
        net.printMarking("Финальная разметка после обработки очереди");

        if (net.getMarking("P4") != 0 || net.getMarking("P5") != 1 ||
            net.getMarking("P6") != 0 || net.getMarking("P7") != 0 ||
            net.getMarking("P3") != 2 || net.getMarking("P8") != 0) {
            throw std::logic_error("Проверка финального состояния не пройдена");
        }

        std::cout << "\nВсе задания обработаны, принтер свободен, очередь пуста.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
