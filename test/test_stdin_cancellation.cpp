/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <atomic>
#include <chrono>
#include <future>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <thread>

#include "zmq.hpp"
#include "zmq_addon.hpp"

#include "nlohmann/json.hpp"

#include "xeus/xmessage.hpp"

#include "xeus-zmq/xserver_zmq.hpp"
#include "xeus-zmq/xzmq_context.hpp"

namespace nl = nlohmann;

namespace
{
    const std::string client_id = "client";

    class test_server : public xeus::xserver_zmq
    {
    public:

        test_server(xeus::xcontext& context, const xeus::xconfiguration& config)
            : xeus::xserver_zmq(context, config, nl::json::error_handler_t::strict)
        {
            register_stdin_listener([this](xeus::xmessage msg)
            {
                m_reply = msg.content().value("value", "");
            });
        }

        using xeus::xserver_zmq::set_stdin_cancellation;

        // Sends an input request, and returns the reply, or nothing if the
        // request was cancelled.
        std::optional<std::string> ask(const std::string& request_id)
        {
            m_reply.reset();
            nl::json header = xeus::make_header("input_request", "tester", "session");
            header["msg_id"] = request_id;
            send_stdin(xeus::xmessage(
                { client_id },
                std::move(header),
                nl::json::object(),
                nl::json::object(),
                { { "prompt", "? " }, { "password", false } },
                xeus::buffer_sequence()
            ));
            return m_reply;
        }

    private:

        void start_impl(xeus::xpub_message) override {}
        void stop_impl() override {}

        std::optional<std::string> m_reply;
    };

    void receive_request(zmq::socket_t& client)
    {
        zmq::multipart_t request;
        request.recv(client);
    }

    // Replies to the request `parent_id`, or with an empty parent header.
    void reply(zmq::socket_t& client, const std::string& value, const std::string& parent_id = "")
    {
        nl::json parent = nl::json::object();
        if (!parent_id.empty())
        {
            parent = xeus::make_header("input_request", "tester", "session");
            parent["msg_id"] = parent_id;
        }

        zmq::multipart_t msg;
        msg.addstr("<IDS|MSG>");
        msg.addstr("");
        msg.addstr(xeus::make_header("input_reply", "tester", "session").dump());
        msg.addstr(parent.dump());
        msg.addstr("{}");
        msg.addstr(nl::json({ { "value", value } }).dump());
        msg.send(client);
    }

    bool check(const std::string& name, const std::optional<std::string>& actual, const std::optional<std::string>& expected)
    {
        const bool ok = actual == expected;
        std::cout << (ok ? "ok: " : "FAILED: ") << name
                  << " (" << actual.value_or("<cancelled>") << ")" << std::endl;
        return ok;
    }
}

int main()
{
    using namespace std::chrono_literals;

    xeus::xkernel_configuration config;
    config.m_signature_scheme = "none";

    auto context = xeus::make_zmq_context();
    test_server server(*context, config);
    server.update_config(config);

    zmq::context_t client_context;
    zmq::socket_t client(client_context, zmq::socket_type::dealer);
    client.set(zmq::sockopt::routing_id, client_id);
    client.set(zmq::sockopt::linger, 0);
    client.connect("tcp://" + config.m_ip + ":" + config.m_stdin_port);

    // The server drops a request for a client that it does not know yet.
    std::this_thread::sleep_for(500ms);

    std::atomic<bool> cancelled{false};
    bool ok = true;

    // The client runs in another thread, and the server in this one.
    auto ask = [&](const std::string& request_id, auto answer)
    {
        auto done = std::async(std::launch::async, [&]()
        {
            receive_request(client);
            answer();
        });
        auto value = server.ask(request_id);
        done.get();
        return value;
    };

    ok &= check("without a cancellation function",
        ask("1", [&]() { reply(client, "a", "1"); }), "a");

    server.set_stdin_cancellation([&]() { return cancelled.load(); });

    ok &= check("answered after a while",
        ask("2", [&]() { std::this_thread::sleep_for(300ms); reply(client, "b", "2"); }), "b");

    ok &= check("empty answer", ask("3", [&]() { reply(client, "", "3"); }), "");

    ok &= check("cancelled", ask("4", [&]() { cancelled = true; }), std::nullopt);

    // This reply arrives before the next request.
    cancelled = false;
    reply(client, "late");
    std::this_thread::sleep_for(300ms);

    // And this one after it.
    ok &= check("late replies are ignored",
        ask("5", [&]() { reply(client, "later", "4"); reply(client, "c", "5"); }), "c");

    ok &= check("reply without a parent header", ask("6", [&]() { reply(client, "d"); }), "d");

    return ok ? 0 : 1;
}
