#pragma once

#include "iface_client.h"
#include "iface_server.h"

#include <optional>

class TransportABC {
public:
    virtual ~TransportABC() = default;

    virtual bool send_to_server(ClientRequest&&) = 0;
    virtual std::optional<ClientRequest> recv_from_client() = 0;
    virtual ClientRequest recv_from_client_blocking() = 0;

    virtual bool send_to_client(ServerResponse&&) = 0;
    virtual std::optional<ServerResponse> recv_from_server() = 0;
    virtual ServerResponse recv_from_server_blocking() = 0;
};
