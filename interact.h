#ifndef INTERACT_H
#define INTERACT_H

#include <boost/fiber/all.hpp>
#include <boost/fiber/buffered_channel.hpp>
#include <iostream>
#include <streambuf>
#include <memory>

// ========== 提前声明全局函数 ==========
extern void solve();
extern void init_s(std::istream& pin, std::ostream& pout);

// ========== 通道 ==========
class FiberChannel {
    static constexpr std::size_t CAPACITY = 65536;
    boost::fibers::buffered_channel<char> ch_{CAPACITY};
public:
    void put(char c) { ch_.push(c); }
    void write(const char* s, std::streamsize n) {
        for (std::streamsize i = 0; i < n; ++i) ch_.push(s[i]);
    }
    int get() {
        char c;
        return (ch_.pop(c) == boost::fibers::channel_op_status::closed) ? EOF : (unsigned char)c;
    }
    void close() { ch_.close(); }
};

// ========== 自定义 streambuf ==========
class FiberInputBuf : public std::streambuf {
    FiberChannel* ch_;
    char single_;
public:
    explicit FiberInputBuf(FiberChannel* c) : ch_(c) { setg(nullptr, nullptr, nullptr); }
protected:
    int_type underflow() override {
        int c = ch_->get();
        if (c == EOF) return traits_type::eof();
        single_ = traits_type::to_char_type(c);
        setg(&single_, &single_, &single_ + 1);
        return traits_type::to_int_type(single_);
    }
};

class FiberOutputBuf : public std::streambuf {
    FiberChannel* ch_;
public:
    explicit FiberOutputBuf(FiberChannel* c) : ch_(c) {}
protected:
    int_type overflow(int_type c) override {
        if (c != traits_type::eof()) ch_->put(traits_type::to_char_type(c));
        return traits_type::not_eof(c);
    }
    std::streamsize xsputn(const char* s, std::streamsize n) override {
        ch_->write(s, n);
        return n;
    }
    int sync() override {
        boost::this_fiber::yield();
        return 0;
    }
};

// ========== 全局交互状态 ==========
namespace interact {

inline std::unique_ptr<FiberChannel> to_interactor;
inline std::unique_ptr<FiberChannel> to_player;

inline std::streambuf* orig_cin_buf  = nullptr;
inline std::streambuf* orig_cout_buf = nullptr;

inline std::unique_ptr<FiberInputBuf>  player_cin_buf;
inline std::unique_ptr<FiberOutputBuf> player_cout_buf;
inline std::unique_ptr<FiberInputBuf>  inter_pin_buf;
inline std::unique_ptr<FiberOutputBuf> inter_pout_buf;

inline std::unique_ptr<std::istream> pin_stream;
inline std::unique_ptr<std::ostream> pout_stream;
inline std::unique_ptr<std::istream> rin_stream;
inline std::unique_ptr<std::ostream> rout_stream;

inline std::istream& rin() { return *rin_stream; }
inline std::ostream& rout() { return *rout_stream; }

// 初始化函数（已能看到全局 solve 和 init_s 的声明）
inline void init_c() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout.tie(nullptr);

    orig_cin_buf  = std::cin.rdbuf();
    orig_cout_buf = std::cout.rdbuf();
    rin_stream = std::make_unique<std::istream>(orig_cin_buf);
    rout_stream = std::make_unique<std::ostream>(orig_cout_buf);

    to_interactor = std::make_unique<FiberChannel>();
    to_player     = std::make_unique<FiberChannel>();

    player_cin_buf = std::make_unique<FiberInputBuf>(to_player.get());
    std::cin.rdbuf(player_cin_buf.get());
    player_cout_buf = std::make_unique<FiberOutputBuf>(to_interactor.get());
    std::cout.rdbuf(player_cout_buf.get());

    inter_pin_buf  = std::make_unique<FiberInputBuf>(to_interactor.get());
    inter_pout_buf = std::make_unique<FiberOutputBuf>(to_player.get());
    pin_stream  = std::make_unique<std::istream>(inter_pin_buf.get());
    pout_stream = std::make_unique<std::ostream>(inter_pout_buf.get());
    pin_stream->sync_with_stdio(false);
    pout_stream->sync_with_stdio(false);

    // 启动交互器 fiber
    boost::fibers::fiber inter_fiber([&] {
        init_s(*pin_stream, *pout_stream);   // 全局函数
        to_player->close();
    });

    // 启动选手 fiber
    boost::fibers::fiber player_fiber([&] {
        solve();                             // 全局函数
        to_interactor->close();
    });

    player_fiber.join();
    inter_fiber.join();

    std::cin.rdbuf(orig_cin_buf);
    std::cout.rdbuf(orig_cout_buf);
}

} // namespace interact

#endif // INTERACT_H