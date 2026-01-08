#pragma once

#include "transport_abc.h"

#include "readerwriterqueue.h"

constexpr int default_queue{10};

class LocalTransport final : public TransportABC {
public:
    LocalTransport(): client_to_server(default_queue), server_to_client(default_queue) {}

    bool send_to_server(ClientRequest&& r) override {
        return client_to_server.try_enqueue(std::move(r));
    }

    ClientRequest recv_from_client_blocking() override {
        ClientRequest result{};
        client_to_server.wait_dequeue(result);
        return result;
    }

    bool send_to_client(ServerResponse&& r) override {
        return server_to_client.try_enqueue(std::move(r));
    }

    std::optional<ServerResponse> recv_from_server() override {
        std::optional<ServerResponse> result{};
        server_to_client.try_dequeue(result);
        return result;
    }

private:
    moodycamel::BlockingReaderWriterQueue<ClientRequest> client_to_server;
    moodycamel::ReaderWriterQueue<ServerResponse> server_to_client;
};
