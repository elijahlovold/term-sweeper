#include "iface_client.h"
#include "iface_server.h"

void SerializeRequest(const ClientRequest& req, WriteBuffer& b) {
    b.write(static_cast<ClientMsgType>(req.index()));
    std::visit([&](auto&& r) {  // universal ref preserves constness/value category
        r.serialize(b);
    }, req);
}

ClientRequest DeserializeRequest(ReadBuffer& b) {
    const ClientMsgType idx = b.read<ClientMsgType>();

    // std::variant_alternative_t<idx>
    switch (idx) {
        case ClientMsgType::NewGame: return ClientNewGame::deserialize(b);
        case ClientMsgType::Load: return ClientLoad::deserialize(b);
        case ClientMsgType::Save: return ClientSave::deserialize(b);
        case ClientMsgType::GetPlayers: return ClientGetPlayers::deserialize(b);
        case ClientMsgType::GetPlayerBoards: return ClientGetPlayerBoards::deserialize(b);
        case ClientMsgType::SelectBoard: return ClientSelectBoard::deserialize(b);
        case ClientMsgType::GetBoard: return ClientGetChunk::deserialize(b);
        case ClientMsgType::MovePlayer: return ClientMovePlayer::deserialize(b);
        case ClientMsgType::Reveal: return ClientReveal::deserialize(b);
        case ClientMsgType::ToggleFlag:return ClientToggleFlag::deserialize(b);
        default:
            throw std::runtime_error("Invalid ClientRequest index");
    }
}

void SerializeResponse(const ServerResponse& rep, WriteBuffer& b) {
    b.write(static_cast<ServerMsgType>(rep.index()));
    std::visit([&](auto&& r) {
        r.serialize(b);
    }, rep);
}

ServerResponse DeserializeResponse(ReadBuffer& b) {
    const ServerMsgType idx = b.read<ServerMsgType>();

    switch (idx) {
    case ServerMsgType::Generic: return ServerGeneric::deserialize(b);
    case ServerMsgType::Board: return ServerChunk::deserialize(b);
    case ServerMsgType::BoardInfo: return ServerBoardInfo::deserialize(b);
    case ServerMsgType::Players: return ServerPlayers::deserialize(b);
    case ServerMsgType::GameEnd: return ServerGameEnd::deserialize(b);
    case ServerMsgType::ServerShutdown: return ServerShutdown{};
    default:
        throw std::runtime_error("Invalid ServerResponse index");
    }
}
