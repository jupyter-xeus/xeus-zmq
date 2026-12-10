/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "xeus-zmq/xdap_event_manager_zmq.hpp"
#include "xeus-zmq/xmiddleware.hpp"
#include "xdap_event_publisher.hpp"

namespace xeus
{
    xdap_event_manager_zmq::xdap_event_manager_zmq(
        xcontext& context,
        const xkernel_configuration& config,
        std::string user_name,
        std::string session_id
    )
        : xdap_event_manager()
        , p_publisher(new xdap_event_publisher(
            context,
            config,
            std::move(user_name),
            std::move(session_id),
            get_socket_linger()))
        , m_running(false)
    {
    }

    xdap_event_manager_zmq::~xdap_event_manager_zmq() = default;

    void xdap_event_manager_zmq::start_event_poller()
    {
        m_running = true;
        // Ensures we don't publish events from a previous
        // debugging session
        std::lock_guard<std::mutex> lock(m_queue_mutex);
        m_message_queue = {};
    }

    void xdap_event_manager_zmq::run_event_poller()
    {
        p_publisher->connect(get_publisher_end_point());
        while(m_running)
        {
            std::unique_lock<std::mutex> lock(m_queue_mutex);
            m_queue_cv.wait(lock, [this]() { return !m_message_queue.empty() || !m_running; });
            if (!m_running)
            {
                break;
            }
            auto msg = std::move(m_message_queue.front());
            m_message_queue.pop();
            lock.unlock();
            xdap_event_manager::handle_event(msg.first, msg.second);
        }
        p_publisher->disconnect(get_publisher_end_point());
    }

    void xdap_event_manager_zmq::stop_event_poller()
    {
        m_running = false;
        m_queue_cv.notify_one();
    }

    void xdap_event_manager_zmq::post_event_impl(nl::json event, nl::json parent_header)
    {
        {
            std::lock_guard<std::mutex> lock(m_queue_mutex);
            m_message_queue.emplace(std::move(event), std::move(parent_header));
        }
        m_queue_cv.notify_one();
    }

    void xdap_event_manager_zmq::publish_event(nl::json message, nl::json parent_header)
    {
        p_publisher->publish_event(std::move(message), std::move(parent_header));
    }

    void xdap_event_manager_zmq::reset()
    {
        xdap_event_manager::clear();
    }
}

