#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <windows.h>

class PetriNet {
public:
    using Arc = std::pair<std::string, int>;

    void addPlace(const std::string& name, int tokens) {
        if (tokens < 0 || placeIndices_.count(name) != 0) {
            throw std::invalid_argument("Invalid or duplicate place: " + name);
        }

        placeIndices_[name] = places_.size();
        places_.push_back({name, tokens});
    }

    void addTransition(const std::string& name,
                       std::vector<Arc> inputs,
                       std::vector<Arc> outputs) {
        if (transitionIndices_.count(name) != 0) {
            throw std::invalid_argument("Duplicate transition: " + name);
        }

        validateArcs(inputs);
        validateArcs(outputs);
        transitionIndices_[name] = transitions_.size();
        transitions_.push_back({name, std::move(inputs), std::move(outputs)});
    }

    bool isEnabled(const std::string& transitionName) const {
        const Transition& transition = getTransition(transitionName);
        return std::all_of(transition.inputs.begin(), transition.inputs.end(),
                           [this](const Arc& arc) {
                               return tokensAt(arc.first) >= arc.second;
                           });
    }

    std::vector<std::string> enabledTransitions() const {
        std::vector<std::string> result;
        for (const Transition& transition : transitions_) {
            if (isEnabled(transition.name)) {
                result.push_back(transition.name);
            }
        }
        return result;
    }

    void fire(const std::string& transitionName) {
        -++


        const Transition& transition = getTransition(transitionName);
        if (!isEnabled(transitionName)) {
            throw std::logic_error("Transition is not enabled: " + transitionName);
        }

        for (const Arc& arc : transition.inputs) {
            places_[placeIndices_.at(arc.first)].tokens -= arc.second;
        }
        for (const Arc& arc : transition.outputs) {
            places_[placeIndices_.at(arc.first)].tokens += arc.second;
        }
    }

    int tokensAt(const std::string& placeName) const {
        return places_.at(placeIndices_.at(placeName)).tokens;
    }

    void printMarking(std::ostream& output) const {
        for (std::size_t i = 0; i < places_.size(); ++i) {
            if (i != 0) {
                output << ", ";
            }
            output << places_[i].name << '=' << places_[i].tokens;
        }
        output << '\n';
    }

private:
    struct Place {
        std::string name;
        int tokens;
    };

    struct Transition {
        std::string name;
        std::vector<Arc> inputs;
        std::vector<Arc> outputs;
    };

    void validateArcs(const std::vector<Arc>& arcs) const {
        for (const Arc& arc : arcs) {
            if (placeIndices_.count(arc.first) == 0 || arc.second <= 0) {
                throw std::invalid_argument("Invalid arc for place: " + arc.first);
            }
        }
    }

    const Transition& getTransition(const std::string& name) const {
        return transitions_.at(transitionIndices_.at(name));
    }

    std::vector<Place> places_;
    std::map<std::string, std::size_t> placeIndices_;
    std::vector<Transition> transitions_;
    std::map<std::string, std::size_t> transitionIndices_;
};

PetriNet createReadersWritersNet() {
    PetriNet net;

    net.addPlace("R1_compute", 1);
    net.addPlace("R1_wait", 0);
    net.addPlace("R1_read", 0);
    net.addPlace("R2_compute", 1);
    net.addPlace("R2_wait", 0);
    net.addPlace("R2_read", 0);
    net.addPlace("W_compute", 1);
    net.addPlace("W_wait", 0);
    net.addPlace("W_write", 0);
    net.addPlace("Gate", 1);
    net.addPlace("FreeSlots", 2);

    for (const std::string reader : {"R1", "R2"}) {
        const std::string compute = reader + "_compute";
        const std::string wait = reader + "_wait";
        const std::string reading = reader + "_read";

        net.addTransition(reader + "_finish_compute",
                          {{compute, 1}}, {{wait, 1}});
        net.addTransition(reader + "_start_read",
                          {{wait, 1}, {"Gate", 1}, {"FreeSlots", 1}},
                          {{reading, 1}, {"Gate", 1}});
        net.addTransition(reader + "_finish_read",
                          {{reading, 1}}, {{compute, 1}, {"FreeSlots", 1}});
    }

    net.addTransition("W_finish_compute", {{"W_compute", 1}}, {{"W_wait", 1}});
    net.addTransition("W_start_write",
                      {{"W_wait", 1}, {"Gate", 1}, {"FreeSlots", 2}},
                      {{"W_write", 1}});
    net.addTransition("W_finish_write",
                      {{"W_write", 1}},
                      {{"W_compute", 1}, {"Gate", 1}, {"FreeSlots", 2}});

    return net;
}

void checkInvariants(const PetriNet& net) {
    const int activeReaders = net.tokensAt("R1_read") + net.tokensAt("R2_read");
    const bool writerActive = net.tokensAt("W_write") == 1;
    const int slotsInUse = writerActive ? 2 : activeReaders;

    if (activeReaders > 2 || (writerActive && activeReaders != 0) ||
        net.tokensAt("FreeSlots") + slotsInUse != 2 ||
        net.tokensAt("Gate") != (writerActive ? 0 : 1)) {
        throw std::logic_error("Petri net invariant violated");
    }

    for (const std::string process : {"R1", "R2", "W"}) {
        const std::vector<std::string> states = process == "W"
            ? std::vector<std::string>{"W_compute", "W_wait", "W_write"}
            : std::vector<std::string>{process + "_compute", process + "_wait",
                                       process + "_read"};
        const int processTokens = net.tokensAt(states[0]) + net.tokensAt(states[1]) +
                                  net.tokensAt(states[2]);
        if (processTokens != 1) {
            throw std::logic_error("Process token invariant violated: " + process);
        }
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    try {
        PetriNet net = createReadersWritersNet();
        const std::vector<std::string> execution{
            "R1_finish_compute",
            "R2_finish_compute",
            "W_finish_compute",
            "R1_start_read",
            "R2_start_read",
            "R1_finish_read",
            "R2_finish_read",
            "W_start_write",
            "W_finish_write",
        };

        std::cout << "Начальная маркировка (по одному токену у каждого процесса "
                     "в вычислениях вне БД):\n";
        net.printMarking(std::cout);

        bool observedConcurrentReaders = false;
        bool observedWriter = false;
        for (std::size_t i = 0; i < execution.size(); ++i) {
            const std::string& transition = execution[i];
            const std::vector<std::string> enabled = net.enabledTransitions();
            // проверка: запланированный переход сейчас включён
            if (std::find(enabled.begin(), enabled.end(), transition) == enabled.end()) {
                throw std::logic_error("Scheduled transition is not enabled: " + transition);
            }

            // срабатывание перехода
            net.fire(transition);
            // проверка инвариантов безопасности после шага
            checkInvariants(net);
            // фиксация: оба читателя были в БД одновременно
            observedConcurrentReaders =
                observedConcurrentReaders ||
                (net.tokensAt("R1_read") == 1 && net.tokensAt("R2_read") == 1);
            // фиксация: писатель был в БД
            observedWriter = observedWriter || net.tokensAt("W_write") == 1;

            // лог шага и новой маркировки
            std::cout << '[' << i + 1 << "] " << transition << " -> ";
            net.printMarking(std::cout);
        }

        // финальная проверка: сценарий показал нужное поведение и всё вернулось в старт
        if (!observedConcurrentReaders || !observedWriter ||
            net.tokensAt("R1_compute") != 1 || net.tokensAt("R2_compute") != 1 ||
            net.tokensAt("W_compute") != 1 || net.tokensAt("FreeSlots") != 2 ||
            net.tokensAt("Gate") != 1) {
            throw std::logic_error("The execution did not demonstrate the required behavior");
        }

        std::cout << "\nСценарий завершён: читатели работали одновременно, "
                     "писатель получил БД только после выхода обоих читателей. "
                     "Все процессы вернулись к вычислениям.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}
