#pragma once
#include "HostInput.hpp"
#include "Transmitter.hpp"
#include "Receiver.hpp"

namespace optical {
class Application {
    Board& board;
    HostInput input;
    Transmitter tx;
    Receiver rx;
    bool alignment = false, ackWaiting = false;
    uint32_t ackDue = 0;
    char deferredAck[24] = {};
    char message[MessageSize] = {};
    bool complete = false;

    static void frameReceived(void* context, char* frame);
    void deferAck(const char* type, const char* id);
    void handleFrame(char* frame);
    void command(const char* cmd);
public:
    explicit Application(Board& b);
    void init();
    void receiveByte(uint8_t byte);
    void run();
    const Receiver& receiver() const;
    const char* receivedMessage() const;
    bool takeReceivedMessage();
};
}
