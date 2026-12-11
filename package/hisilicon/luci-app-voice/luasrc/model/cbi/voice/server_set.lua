local ucim = require "luci.model.uci"
local uci = ucim.cursor()
 
m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "SipBasicAttr")
s.anonymous=true

o = s:option(Value, "proxy_server", translate("Proxy Server"))
o.placeholder = "0.0.0.0"
o.datatype    = "host"
o.default     = "0.0.0.0"

o = s:option(Value, "proxy_server_port", translate("Proxy Server Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Value, "registrar_server", translate("Registrar Server"))
o.placeholder = "0.0.0.0"
o.datatype    = "host"
o.default     = "0.0.0.0"

o = s:option(Value, "registrar_server_port", translate("Registrar Server Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Value, "outbound_proxy_server", translate("Outbound Proxy Server"))
o.placeholder = "0.0.0.0"
o.datatype    = "host"
o.default     = "0.0.0.0"

o = s:option(Value, "outbound_proxy_server_port", translate("Outbound Proxy Server Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Value, "standby_proxy_server", translate("Standby Proxy Server"))
o.placeholder = "0.0.0.0"
o.datatype    = "host"
o.default     = "0.0.0.0"

o = s:option(Value, "standby_proxy_server_port", translate("Standby Proxy Server Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Value, "standby_registrar_server", translate("Standby Registrar Server"))
o.placeholder = "0.0.0.0"
o.datatype    = "host"
o.default     = "0.0.0.0"

o = s:option(Value, "standby_registrar_server_port", translate("Standby Registrar Server Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Value, "standby_outbound_proxy_server", translate("Standby Outbound Proxy Server"))
o.placeholder = "0.0.0.0"
o.datatype    = "host"
o.default     = "0.0.0.0"

o = s:option(Value, "standby_outbound_proxy_server_port", translate("Standby Outbound Proxy Server Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Flag, "heart_beat_switch", translate("Heart Beat Switch"))

o = s:option(Value, "heart_beat_cycle", translate("Heart Beat Cycle"), translate("Seconds"))
o.default     = "60"

function m.on_after_apply(self,map)
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.SipBasicAttr')
end

return m 
