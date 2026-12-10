/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "xeus-zmq/xdebugger_zmq.hpp"

namespace xeus
{

    xdebugger_zmq::xdebugger_zmq(
        xcontext& context,
        const xkernel_configuration& config,
        std::string user_name,
        std::string session_id
    )
        : m_event_manager(context, config, user_name, session_id)
    {
        xdebugger::register_event_manager(m_event_manager);
    }

    xdebugger_zmq::~xdebugger_zmq()
    {
        m_event_manager.stop_event_poller();
    }

    void xdebugger_zmq::start_impl()
    {
        m_event_manager.start_event_poller();
        m_event_runner = xthread(&xdap_event_manager_zmq::run_event_poller, &m_event_manager);
    }

    void xdebugger_zmq::stop_impl()
    {
        m_event_manager.stop_event_poller();
        // Prevents the control thread from hanging
        // if the debugger is restarted before the
        // event runner thread has finished to execute.
        if (m_event_runner.joinable())
        {
            m_event_runner.join();
        }
        m_event_manager.reset();
    }
}
