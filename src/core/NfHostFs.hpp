#pragma once

#include <cstdint>
#include <memory>
#include <string>

struct NfArgs;

class NfHostFs {
public:
    NfHostFs();
    ~NfHostFs();

    NfHostFs(const NfHostFs&) = delete;
    NfHostFs& operator=(const NfHostFs&) = delete;

    bool mount(const std::string& path, unsigned drive, bool writable = false);
    bool mounted() const;
    void unmount();
    void reset();
    int32_t call(uint32_t sub, NfArgs& a);

private:
    struct State;
    [[maybe_unused]] uint32_t nextId_ = 1;
    std::unique_ptr<State> state_;
};
