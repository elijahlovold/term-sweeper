// #pragma once
//
// #include "transport_abc.h"
//
// class AsioTransport final : public ITransport {
// public:
//     void send_to_server(ClientRequest&& r) override {
//         serialize_and_send(r);
//     }
//
//     ClientRequest recv_from_client_blocking() override {
//         return try_deserialize<ClientRequest>();
//     }
//
//     void send_to_client(ServerResponse&& r) override {
//         serialize_and_send(r);
//     }
//
//     std::optional<ServerResponse> recv_from_server() override {
//         return try_deserialize<ServerResponse>();
//     }
//
// private:
//     // asio::io_context, socket, buffers
//
// };






// #pragma once
//
// #include "transport_abc.h"
//
// #include <asio.hpp>
// #include <cstdint>
// #include <vector>
// #include <optional>
//
// class RemoteTransport final : public TransportABC {
// public:
//     explicit RemoteTransport(asio::ip::tcp::socket socket)
//         : socket_(std::move(socket)) {}
//
//     bool send_to_server(ClientRequest&& r) override {
//         return send_msg(r.serialize());
//     }
//
//     ClientRequest recv_from_client_blocking() override {
//         auto buf = recv_msg_blocking();
//         return ClientRequest::deserialize(buf);
//     }
//
//     bool send_to_client(ServerResponse&& r) override {
//         return send_msg(r.serialize());
//     }
//
//     std::optional<ServerResponse> recv_from_server() override {
//         if (!socket_.available())
//             return std::nullopt;
//
//         auto buf = recv_msg_blocking();
//         return ServerResponse::deserialize(buf);
//     }
//
// private:
//     bool send_msg(const std::vector<uint8_t>& payload) {
//         uint32_t len = payload.size();
//         std::array<asio::const_buffer, 2> bufs{
//             asio::buffer(&len, sizeof(len)),
//             asio::buffer(payload)
//         };
//
//         asio::error_code ec;
//         asio::write(socket_, bufs, ec);
//         return !ec;
//     }
//
//     std::vector<uint8_t> recv_msg_blocking() {
//         uint32_t len = 0;
//         asio::read(socket_, asio::buffer(&len, sizeof(len)));
//
//         std::vector<uint8_t> buf(len);
//         asio::read(socket_, asio::buffer(buf));
//         return buf;
//     }
//
//     asio::ip::tcp::socket socket_;
// };
