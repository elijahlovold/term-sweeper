#pragma once

#include "transport_abc.h"
#include "iface_client.h"
#include "iface_server.h"
#include "utils.h"

#include "asio.hpp"
#include "plog/Log.h"

#include <cstdint>
#include <netinet/in.h>
#include <vector>
#include <optional>

// TODO: htonl all raw requests

class TransportRemote final : public TransportABC {
public:
    explicit TransportRemote(asio::ip::tcp::socket socket)
        : socket_(std::move(socket)) {}

    ~TransportRemote() override {
        asio::error_code ec;
        socket_.shutdown(asio::ip::tcp::socket::shutdown_both, ec);
        socket_.close(ec);
    }

    bool send_to_server(ClientRequest&& r) override {
        write_buffer.data.clear();
        SerializeRequest(r, write_buffer);
        PLOGD << "Sending request to server: " << r.index();
        return send_msg();
    }

    std::optional<ClientRequest> recv_from_client() override {
        if (!socket_.available())
            return std::nullopt;

        recv_msg_blocking();
        return DeserializeRequest(read_buffer);
    }

    ClientRequest recv_from_client_blocking() override {
        recv_msg_blocking();
        return DeserializeRequest(read_buffer);
    }

    bool send_to_client(ServerResponse&& r) override {
        write_buffer.data.clear();
        SerializeResponse(r, write_buffer);
        PLOGD << "Sending response to client: " << r.index();
        return send_msg();
    }

    std::optional<ServerResponse> recv_from_server() override {
        if (!socket_.available())
            return std::nullopt;

        recv_msg_blocking();
        return DeserializeResponse(read_buffer);
    }

    ServerResponse recv_from_server_blocking() override {
        recv_msg_blocking();
        return DeserializeResponse(read_buffer);
    }

private:
    asio::ip::tcp::socket socket_;
    ReadBuffer read_buffer;
    WriteBuffer write_buffer;

    bool send_msg() {
        uint32_t len = htonl(write_buffer.data.size());
        std::array<asio::const_buffer, 2> bufs{
            asio::buffer(&len, sizeof(len)),
            asio::buffer(write_buffer.data)
        };

        PLOGD << "Length of message sending: " << write_buffer.data.size();

        asio::error_code ec;
        asio::write(socket_, bufs, ec);
        write_buffer.data.clear();
        return !ec;
    }

    void recv_msg_blocking() {
        uint32_t len = 0;
        asio::read(socket_, asio::buffer(&len, sizeof(len)));
        len = ntohl(len);

        PLOGD << "Length of message recieved: " << len;

        read_buffer.data.resize(len);
        read_buffer.rd = 0;
        asio::read(socket_, asio::buffer(read_buffer.data));
    }

};
