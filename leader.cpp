#include <iostream>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <unordered_set>

class Leader {
public:
    static const int DEFAULT_N = 10;
    
private:
    static const int MAX_FOLLOWERS = 100;
    
    int n;                          // Number of followers
    int shmid;                      // Shared memory ID
    int* M;                         // Pointer to shared memory
    std::unordered_set<int> sums;  // Set to store sums

public:
    Leader(int num_followers = DEFAULT_N) : n(num_followers) {
        if (n > MAX_FOLLOWERS) {
            throw std::runtime_error("Error: n cannot exceed " + std::to_string(MAX_FOLLOWERS));
        }
        initializeSharedMemory();
    }

    ~Leader() {
        cleanup();
    }

    void run() {
        std::cout << "Wait for the moment.\n";
        waitForFollowers();
        processLoop();
    }

private:
    void initializeSharedMemory() {
        // Create shared memory
        key_t key = ftok("/", 'M');
        if (key == -1) {
            throw std::runtime_error("ftok error");
        }

        // Size of shared memory: M[0] to M[3+n]
        shmid = shmget(key, (4 + n) * sizeof(int), IPC_CREAT | IPC_EXCL | 0666);
        if (shmid == -1) {
            throw std::runtime_error("shmget error");
        }

        M = static_cast<int*>(shmat(shmid, nullptr, 0));
        if (M == reinterpret_cast<int*>(-1)) {
            throw std::runtime_error("shmat error");
        }

        // Initialize shared memory
        M[0] = n;          // Number of followers
        M[1] = 0;          // Number of followers joined
        M[2] = 0;          // Turn (0 for leader)
    }

    void waitForFollowers() const {
        while (M[1] < n) {
            usleep(100000);  // Sleep to reduce CPU usage
        }
    }

    void processLoop() {
        srand(time(nullptr));
        bool duplicate_found = false;

        while (!duplicate_found) {
            // Wait for turn
            while (M[2] != 0 && M[2] != -n) {
                usleep(10000);
            }

            if (M[2] == -n) {  // Last round
                M[2] = -1;     // Signal termination to F1
                break;
            }

            // Generate random number and write to M[3]
            M[3] = (rand() % 99) + 1;

            // Calculate and print sum
            int sum = calculateSum();
            printSum();

            // Check if sum is duplicate
            if (sums.find(sum) != sums.end()) {
                M[2] = -1;  // Signal termination
                duplicate_found = true;
            } else {
                sums.insert(sum);
                M[2] = 1;   // Give turn to F1
            }
        }

        // Wait for last follower to signal
        while (M[2] != -n) {
            usleep(10000);
        }
    }

    int calculateSum() const {
        int sum = M[3];
        for (int i = 1; i <= n; i++) {
            sum += M[3 + i];
        }
        return sum;
    }

    void printSum() const {
        std::cout << M[3];
        for (int i = 1; i <= n; i++) {
            std::cout << " + " << M[3 + i];
        }
        std::cout << " = " << calculateSum() << std::endl;
    }

    void cleanup() {
        shmdt(M);
        shmctl(shmid, IPC_RMID, nullptr);
    }
};

int main(int argc, char* argv[]) {
    try {
        int n = (argc > 1) ? std::stoi(argv[1]) : Leader::DEFAULT_N;
        Leader leader(n);
        leader.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}