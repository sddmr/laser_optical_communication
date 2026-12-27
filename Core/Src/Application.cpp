#include "optical/Application.hpp"
#include <stdio.h>
#include <string.h>

namespace optical {
void Application::frameReceived(void* context, char* frame)
{
    static_cast<Application*>(context)->handleFrame(frame);
}

void Application::deferAck(const char* type, const char* id)
{
    snprintf(deferredAck, sizeof(deferredAck), "%s|%s", type, id);
    ackWaiting = true;
    ackDue = board.tick() + 2000;
}

void Application::handleFrame(char* frame)
{
    if (!FrameCodec::validate(frame)) { board.report("EV|BAD_FRAME\n"); return; }
    if (strncmp(frame, "D|", 2) == 0) {
        char* split = strchr(frame + 2, '|');
        if (!split) { board.report("EV|BAD_FRAME\n"); return; }
        *split = 0;
        board.report("RX|D|"); board.report(frame + 2); board.report("|");
        board.report(split + 1); board.report("\n");
        strncpy(message, split + 1, sizeof(message) - 1);
        message[sizeof(message) - 1] = 0;
        complete = true;
        deferAck("K", frame + 2);
    } else if (strncmp(frame, "T|", 2) == 0) {
        board.report("EV|TEST_RX|"); board.report(frame + 2); board.report("\n");
        deferAck("A", frame + 2);
    } else if (strncmp(frame, "A|", 2) == 0) {
        board.report("EV|TEST_ACK|"); board.report(frame + 2); board.report("\n");
    } else if (strncmp(frame, "K|", 2) == 0) {
        board.report("EV|DATA_ACK|"); board.report(frame + 2); board.report("\n");
    }
}

void Application::command(const char* cmd)
{
    if (cmd[0] == 'A' && cmd[1] == '|') {
        alignment = cmd[2] == '1';
        if (!alignment) rx.disarm();
        board.writeLight(alignment);
        board.report(alignment ? "EV|ALIGN|1\n" : "EV|ALIGN|0\n");
    } else if ((cmd[0] == 'D' || cmd[0] == 'T') && cmd[1] == '|') {
        if (alignment) board.report("EV|ALIGN_ACTIVE\n");
        else if (!tx.start(cmd)) board.report("EV|BUSY\n");
    } else board.report("EV|BAD_COMMAND\n");
}

Application::Application(Board& b) : board(b), tx(b), rx(b, frameReceived, this)
{}

void Application::init()
{
    board.writeLight(false); board.setIndicator(false);
}

void Application::receiveByte(uint8_t byte)
{
    input.receive(byte);
}

void Application::run()
{
    uint32_t now = board.tick();
    char cmd[MessageSize];
    if (!tx.busy() && input.take(board, cmd)) command(cmd);
    tx.run(now);
    if (!tx.busy() && ackWaiting && !alignment && static_cast<int32_t>(now - ackDue) >= 0) {
        ackWaiting = false;
        tx.start(deferredAck);
        deferredAck[0] = 0;
    }
    rx.run(now, alignment);
}

const Receiver& Application::receiver() const
{
    return rx;
}

const char* Application::receivedMessage() const
{
    return message;
}

bool Application::takeReceivedMessage()
{
    bool result = complete;
    complete = false;
    return result;
}
}
