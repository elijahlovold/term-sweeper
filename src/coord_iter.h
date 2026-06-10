#include "chunk.h"
#include "utils.h"

#include <cctype>
#include <cstdint>
#include <memory>
#include <xxhash.h>

#include <vector>
#include <limits.h>

#define LOCAL_BUFFER_SIZE_BYTES 1024
#define SALT 0xFEFEFEFE

const std::int64_t xy_switch = 0xABCDEFABCDEF;

using ChunkCoord = Vec2<std::int64_t>;

class AxisIter {
public:
    AxisIter(XXH64_state_t* superblock_hasher) : superblock_hasher(superblock_hasher) {
        Reset();
    };

    void Reset() {
        is_negative = false;
        first_digit = true;
    }

    int IngestChar(char in_char) {
        if (first_digit) {
            first_digit = false;
            if (in_char == '-') {
                is_negative = true;
                return 1;
            }
        }

        if (!std::isdigit(static_cast<unsigned char>(in_char))) {
            return -1;
        }

        XXH64_update(superblock_hasher, &in_char, 1);
        return 1;
    }

private:
    XXH64_state_t* superblock_hasher;

    bool is_negative;
    bool first_digit;

};

/* This class is responsible for inputting coords from the user and converting them to 
 * a superblock hash, chunk hash, and chunk coords. */
class CoordIter {
public:
    CoordIter() : axis{INGEST_X} {
        superblock_hasher = XXH64_createState();
        axis_x = std::make_unique<AxisIter>(superblock_hasher);
        axis_y = std::make_unique<AxisIter>(superblock_hasher);
        ClearDigest();
    }
    ~CoordIter() {
        free(superblock_hasher);
    }

    void ClearDigest() {
        XXH64_reset(superblock_hasher, SALT);
        axis = INGEST_X;
        axis_x->Reset();
        axis_y->Reset();
    }

    int IngestX(char in_char) {
        if (axis == INGEST_Y) return -1;
        axis_x->IngestChar(in_char);
        return 1;
    }

    void IngestY(char in_char) {
        CheckYMode();
        axis_y->IngestChar(in_char);
    }

    ChunkSeed GetChunk();
    std::vector<ChunkSeed> GetVisibleChunks();

private:
    XXH64_state_t* superblock_hasher;

    enum IngestionAxis {
        INGEST_X,
        INGEST_Y,
    };
    IngestionAxis axis;

    std::unique_ptr<AxisIter> axis_x;
    std::unique_ptr<AxisIter> axis_y;

    void CheckYMode() {
        // we need a switch block to prevent (123, 1) from looking like (1, 231). now, it looks like:
        // (123, 1) -> (123, xy_switch, 1) and (1, 231) -> (1, xy_switch, 231)
        if (axis == INGEST_X) {
            XXH64_update(superblock_hasher, &xy_switch, sizeof(xy_switch));
            axis = INGEST_Y;
        }
    }

};
