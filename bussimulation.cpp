#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <chrono>

using namespace std;

const int N = 5; // Number of passengers per bus

mutex mtx;
condition_variable cv_gate_open;
condition_variable cv_bus_depart;

int waiting_passengers = 0;
int boarded_passengers = 0;
bool gate_open = false;
bool bus_departed = true;

void passenger(int id) {
    unique_lock<mutex> lock(mtx);

    // Wait until gate is open and bus hasn't departed
    while (!gate_open || boarded_passengers >= N) {
        cv_gate_open.wait(lock);
    }

    // Passenger boards
    cout << "Passenger " << id << " boarded\n";
    boarded_passengers++;

    // Last passenger signals the bus
    if (boarded_passengers == N) {
        cout << "All " << N << " passengers boarded. Notifying bus to depart.\n";
        cv_bus_depart.notify_one();
    }

    // Unlock
}

void bus(int bus_id) {
    unique_lock<mutex> lock(mtx);

    // Wait for the previous bus to depart
    while (!bus_departed) {
        cv_bus_depart.wait(lock);
    }

    // Start boarding phase
    cout << "Bus " << bus_id << ": Gate opened for " << N << " passengers.\n";
    gate_open = true;
    boarded_passengers = 0;
    bus_departed = false;

    cv_gate_open.notify_all(); // Let passengers board

    // Wait until N passengers have boarded
    cv_bus_depart.wait(lock, [] { return boarded_passengers == N; });

    // Close gate and depart
    gate_open = false;
    bus_departed = true;
    cout << "Bus " << bus_id << " is departing with " << N << " passengers.\n";

    // Simulate bus travel
    lock.unlock();
    this_thread::sleep_for(chrono::seconds(2));
    lock.lock();
    cv_gate_open.notify_all(); // Allow next batch of passengers to board
}

int main() {
    const int total_passengers = 15; // Example
    int total_buses = total_passengers / N;

    vector<thread> passenger_threads;
    vector<thread> bus_threads;

    int pid = 1;

    for (int i = 0; i < total_buses; i++) {
        bus_threads.push_back(thread(bus, i + 1));

        // Simulate staggered passenger arrivals
        for (int j = 0; j < N; j++) {
            this_thread::sleep_for(chrono::milliseconds(100)); // Delay between passenger arrival
            passenger_threads.push_back(thread(passenger, pid++));
        }

        // Join all passengers of this bus
        for (int j = 0; j < N; j++) {
            passenger_threads.back().join();
            passenger_threads.pop_back();
        }

        bus_threads.back().join();
        bus_threads.pop_back();
    }

    return 0;
}
