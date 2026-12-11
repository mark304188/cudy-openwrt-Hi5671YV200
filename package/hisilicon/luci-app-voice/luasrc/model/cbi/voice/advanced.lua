
local ucim = require "luci.model.uci"
local uci = ucim.cursor()

m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "AdvancedAttr")
s.anonymous=true

o = s:option(DummyValue, "global_set", translate("Global Settings"))

o = s:option(ListValue, "uri_type", translate("URI Type"))
o.default     = "0"
o:value("0", translate("SIP"))
o:value("1", translate("TEL"))

o = s:option(ListValue, "dtmf_method", translate("dtmf_method"))
o.default     = "1"
o:value("0", translate("RFC2833"))
o:value("1", translate("InBand"))
o:value("2", translate("SIPInfo"))

o = s:option(Value, "sip_local_port", translate("Local Port"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "5060"

o = s:option(Value, "sip_dscp_mark", translate("SIP DSCP Mark Set"), translate("(0~63)"))
o.datatype    = "range(0, 63)"
o.default     = "26"

o = s:option(Value, "rtp_dscp_mark", translate("RTP DSCP Mark Set"), translate("(0~63)"))
o.datatype    = "range(0, 63)"
o.default     = "46"

o = s:option(Value, "register_expire_time", translate("Registration Expiration Time"), translate("(1-2147483647)Seconds"))
o.datatype    = "range(0, 2147483647)"
o.default     = "1800"

o = s:option(Value, "register_retry_interval", translate("Register Retry Interval"), translate("(1-2147483647)Seconds"))
o.datatype    = "range(0, 2147483647)"
o.default     = "60"

s1 = m:section(TypedSection, "SipAdvanced")
s1.anonymous=true

o = s1:option(Value, "session_update_time", translate("Session Update Time"), translate("(2~65535)Minutes"))
o.datatype    = "range(2, 65535)"
o.default     = "30"

o = s1:option(Flag, "require_timer", translate("Require Timer"))

o = s:option(Value, "rtp_port_start", translate("Rpt Port Start"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "10000"

o = s:option(Value, "rtp_port_end", translate("Rpt Port End"), translate("(0~65535)"))
o.datatype    = "range(0, 65535)"
o.default     = "20000"

o = s:option(Flag, "prack_enable", translate("Prack Enable"))

o = s:option(Flag, "boot_deregister_enable", translate("Boot Deregister Enable"))

o = s:option(Value, "flash_min_time", translate("Flash Min Time"), translate("(50-900)Milliseconds"))
o.datatype    = "range(50, 900)"
o.default     = "500"

o = s:option(Value, "flash_max_time", translate("Flash Max Time"), translate("(50-900)Milliseconds"))
o.datatype    = "range(50, 900)"
o.default     = "500"

o = s:option(Flag, "vadcng_enable", translate("Vadcng Enable"))

s = m:section(TypedSection, "ExhaleGain", translate("basic_user_set"))
s.template = "cbi/tblsection"
s.anonymous = true

o = s:option(DummyValue, "basic_user_set_line_id", translate("Line ID"))
o.default = "1"

o = s:option(ListValue, "transmit_gain", translate("DSP Transmit Gain Value"))
o.default     = "0"
o:value("-14", translate("-14"))
o:value("-13", translate("-13"))
o:value("-12", translate("-12"))
o:value("-11", translate("-11"))
o:value("-10", translate("-10"))
o:value("-9", translate("-9"))
o:value("-8", translate("-8"))
o:value("-7", translate("-7"))
o:value("-6", translate("-6"))
o:value("-5", translate("-5"))
o:value("-4", translate("-4"))
o:value("-3", translate("-3"))
o:value("-2", translate("-2"))
o:value("-1", translate("-1"))
o:value("0", translate("0"))
o:value("1", translate("1"))
o:value("2", translate("2"))
o:value("3", translate("3"))
o:value("4", translate("4"))

o = s:option(ListValue, "receive_gain", translate("DSP Receive Gain Value"))
o.default     = "0"
o:value("-14", translate("-14"))
o:value("-13", translate("-13"))
o:value("-12", translate("-12"))
o:value("-11", translate("-11"))
o:value("-10", translate("-10"))
o:value("-9", translate("-9"))
o:value("-8", translate("-8"))
o:value("-7", translate("-7"))
o:value("-6", translate("-6"))
o:value("-5", translate("-5"))
o:value("-4", translate("-4"))
o:value("-3", translate("-3"))
o:value("-2", translate("-2"))
o:value("-1", translate("-1"))
o:value("0", translate("0"))
o:value("1", translate("1"))
o:value("2", translate("2"))
o:value("3", translate("3"))
o:value("4", translate("4"))

o = s:option(Flag, "echo_enable", translate("Echo Enable"))
o.default   = true

function m.on_after_apply(self,map)
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.AdvancedAttr')
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.ExhaleGain')
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.SipAdvanced')
end

return m 
