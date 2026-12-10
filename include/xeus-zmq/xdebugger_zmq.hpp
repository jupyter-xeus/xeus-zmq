/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#ifndef XEUS_DEBUGGER_ZMQ_HPP
#define XEUS_DEBUGGER_ZMQ_HPP

#include "xeus/xdebugger.hpp"
#include "xdap_event_manager_zmq.hpp"
#include "xeus-zmq.hpp"
#include "xthread.hpp"

namespace xeus
{
    class XEUS_ZMQ_API xdebugger_zmq : public xdebugger
    {
    public:

        virtual ~xdebugger_zmq();

    protected:

        xdebugger_zmq(
            xcontext& context,
            const xkernel_configuration& config,
            std::string user_name,
            std::string session_id
        );

    protected:

        void start_impl();
        void stop_impl();

    private:

        xdap_event_manager_zmq m_event_manager;
        xthread m_event_runner;
    };
}

#endif
