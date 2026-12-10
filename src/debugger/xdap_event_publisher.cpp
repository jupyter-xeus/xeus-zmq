/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "xdap_event_publisher.hpp"
#include "../common/xzmq_serializer.hpp"

namespace xeus
{
    xdap_event_publisher::xdap_event_publisher(
        xcontext& context,
        const xkernel_configuration& config,
        std::string user_name,
        std::string session_id,
        int socket_linger
    )
        : m_user_name(std::move(user_name))
        , m_session_id(std::move(session_id))
        , p_authentication(xeus::make_xauthentication(config.m_signature_scheme, config.m_key))
        , m_publisher(context.get_wrapped_context<zmq::context_t>(), zmq::socket_type::pub)
    {
        m_publisher.set(zmq::sockopt::linger, socket_linger);
    }


    void xdap_event_publisher::connect(std::string publisher_end_point)
    {
        m_publisher.connect(publisher_end_point);
    }

    void xdap_event_publisher::disconnect(std::string publisher_end_point)
    {
        m_publisher.disconnect(publisher_end_point);
    }

    void xdap_event_publisher::publish_event(nl::json event, nl::json parent_header)
    {
        nl::json header = xeus::make_header("debug_event", m_user_name, m_session_id);
        xeus::xpub_message msg("debug_event",
                                std::move(header),
                                std::move(parent_header),
                                nl::json::object(),
                                std::move(event),
                                xeus::buffer_sequence());
        zmq::multipart_t wire_msg = xzmq_serializer::serialize_iopub(std::move(msg), *p_authentication);
        //std::move(msg).serialize(wire_msg, *p_auth);
        wire_msg.send(m_publisher);
    }
}
