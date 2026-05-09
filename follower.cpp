#include <iostream>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <stdexcept>

class Follower {
private:
    int* M;              // Pointer to shared memory
    int follower_id;     // ID of this follower

public:
    Follower(int* shared_memory, int id) 
        : M(shared_memory), follower_id(id) {
        std::cout << "follower " << follower_id << " joins\n";
    }

    void run() {
        srand(time(nullptr) ^ (follower_id * 1000));

        while (true) {
            // Wait for turn
            while (M[2] != follower_id && M[2] != -follower_id) {
                usleep(10000);
            }

            if (M[2] == -follower_id) {  // Termination signal
                handleTermination();
                break;
            }

            processNormalTurn();
        }
    }

private:
    void handleTermination() {
        std::cout << "follower " << follower_id << " leaves\n";
        // Signal next process
        if (follower_id < M[0]) {
            M[2] = -(follower_id + 1);
        } else {
            M[2] = -M[0];  // Signal leader for last round
        }
    }

    void processNormalTurn() {
        // Generate random number and write to shared memory
        M[3 + follower_id] = (rand() % 9) + 1;

        // Give turn to next process
        if (follower_id < M[0]) {
            M[2] = follower_id + 1;
        } else {
            M[2] = 0;  // Give turn back to leader
        }
    }
};

class FollowerManager {
public:
    static const int DEFAULT_NF = 1;

private:
    int nf;     // Number of followers to create
    int* M;     // Pointer to shared memory
    int shmid;  // Shared memory ID

public:
    FollowerManager(int num_followers = DEFAULT_NF) : nf(num_followers) {
        initializeSharedMemory();
    }

    ~FollowerManager() {
        cleanup();
    }

    void createFollowers() {
        for (int i = 0; i < nf; i++) {
            pid_t pid = fork();
            
            if (pid == 0) {  // Child process
                handleChildProcess();
                exit(0);
            }
        }

        // Parent waits for all children
        while (wait(nullptr) > 0);
    }

private:
    void initializeSharedMemory() {
        key_t key = ftok("/", 'M');
        if (key == -1) {
            throw std::runtime_error("ftok error");
        }

        shmid = shmget(key, 0, 0666);
        if (shmid == -1) {
            throw std::runtime_error("Leader not running");
        }

        M = static_cast<int*>(shmat(shmid, nullptr, 0));
        if (M == reinterpret_cast<int*>(-1)) {
            throw std::runtime_error("shmat error");
        }
    }

    void handleChildProcess() {
        // Try to join as a follower
        int follower_id = __sync_add_and_fetch(&M[1], 1);
        
        if (follower_id > M[0]) {
            std::cout << "follower error: " << M[0] 
                     << " followers have already joined\n";
            return;
        }
        
        Follower follower(M, follower_id);
        follower.run();
    }

    void cleanup() {
        shmdt(M);
    }
};

int main(int argc, char* argv[]) {
    try {
        int nf = (argc > 1) ? std::stoi(argv[1]) : FollowerManager::DEFAULT_NF;
        FollowerManager manager(nf);
        manager.createFollowers();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}