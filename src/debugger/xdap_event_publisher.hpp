/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#ifndef XEUS_DAP_EVENT_PUBLISHER_HPP
#define XEUS_DAP_EVENT_PUBLISHER_HPP

#include <string>

#include "zmq.hpp"
#include "nlohmann/json.hpp"

#include "xeus/xeus_context.hpp"
#include "xeus/xkernel_configuration.hpp"

#include "xeus-zmq/xeus-zmq.hpp"
#include "../common/xauthentication.hpp"

namespace nl = nlohmann;

namespace xeus
{
    class XEUS_ZMQ_API xdap_event_publisher
    {
    public:

        xdap_event_publisher(
            xcontext& context,
            const xkernel_configuration& config,
            std::string user_name,
            std::string session_id,
            int socket_linger
        );

        void connect(std::string publisher_end_point);
        void disconnect(std::string publisher_ed_point);
        void publish_event(nl::json event, nl::json parent_header);

    private:

        std::string m_user_name;
        std::string m_session_id;

        using authentication_ptr = std::unique_ptr<xauthentication>;
        authentication_ptr p_authentication;

        zmq::socket_t m_publisher;
    };
}

#endif
