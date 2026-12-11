local ucim  = require "luci.model.uci"
local uci   = ucim.cursor()

m = Map("voice")
m.apply_on_parse = false
s = m:section(TypedSection, "AdvSup")
s.anonymous = true

o = s:option(ListValue, "time_sync_mode", translate("Time Synchronization"))
o.default   = "0"
o:value("0", translate("No Synch"))
o:value("1", translate("Synchronize System Time"))
o:value("2", translate("Synchronize Time On Core Network"))

o = s:option(ListValue, "callid_show_mode", translate("Calling Line Identification Presentation(CLIP)"))
o.default   = "0"
o:value("0", translate("No Enabled"))
o:value("1", translate("DTMF"))
o:value("2", translate("FSK"))

o = s:option(Flag, "subscribe_enable", translate("Service Subscription"))
o.default   = true

s = m:section(TypedSection, "HotlineService", translate("Line related settings"))
s.template  = "cbi/tblsection"
s.anonymous = true

o = s:option(DummyValue, "line_id", translate("Line ID"))
o.default   = "1"

o = s:option(Flag, "polarity_reverse_enable", translate("Polarity Reversal"))
o.default   = true

o = s:option(Flag, "hotline_enable", translate("Hotline"))
o.default   = true

o = s:option(Value, "hotline_timer", translate("Hotline Delay[0-15]Seconds"))
o.datatype  = "range(0, 15)"
o.default   = "5"

o = s:option(Value, "hotline_number", translate("Hotline Number"))
o.default   = "10000"

o = s:option(Flag, "call_waiting_enable", translate("Call Waiting Enable"))
o.default   = true

o = s:option(ListValue, "three_way_call", translate("Three-party Call Control Mode"))
o.default   = "0"
o:value("0", translate("Terminal Local"))
o:value("1", translate("Servers"))

o = s:option(Value, "conference_url", translate("Conference URL"))
o.default   = "40010001"

function m.on_after_apply(self,map)
    luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.AdvSup')
	luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.HotlineService')
end

return m 