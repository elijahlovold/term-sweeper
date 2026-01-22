#pragma once

#include "transport_abc.h"

#include "readerwriterqueue.h"

constexpr int default_queue{10};

class TransportLocal final : public TransportABC {
public:
    TransportLocal(): client_to_server(default_queue), server_to_client(default_queue) {}

    bool send_to_server(ClientRequest&& r) override {
        return client_to_server.try_enqueue(r);
    }

    std::optional<ClientRequest> recv_from_client() override {
        std::optional<ClientRequest> result{};
        client_to_server.try_dequeue(result);
        return result;
    }

    ClientRequest recv_from_client_blocking() override {
        ClientRequest result{};
        client_to_server.wait_dequeue(result);
        return result;
    }

    bool send_to_client(ServerResponse&& r) override {
        return server_to_client.try_enqueue(r);
    }

    std::optional<ServerResponse> recv_from_server() override {
        std::optional<ServerResponse> result{};
        server_to_client.try_dequeue(result);
        return result;
    }

    ServerResponse recv_from_server_blocking() override {
        ServerResponse result{};
        server_to_client.wait_dequeue(result);
        return result;
    }

private:
    moodycamel::BlockingReaderWriterQueue<ClientRequest> client_to_server;
    moodycamel::BlockingReaderWriterQueue<ServerResponse> server_to_client;
};
