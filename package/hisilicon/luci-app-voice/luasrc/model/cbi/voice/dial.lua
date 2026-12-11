local ucim   = require "luci.model.uci"
local uci    = ucim.cursor()

m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "DigitAttr")
s.anonymous  = true

o = s:option(Flag, "digitmap_enable", translate("DigitMap"))
o.default    = true

o = s:option(TextValue, "digitmap", translate("Dial Rules"))
o.rows       = 10
o.default    = "X*.X.#|#X.*.X.##|#X.*.X.T|#X.*.X.#T|X*.X.T|**.X.*.X.*.X.##|**.X.*.X.*.X.#T|#X.*.X.*.X.##"

o = s:option(ListValue, "digitmap_match_mode", translate("Matching Mode"))
o.default    = "0"
o:value("0", translate("Longest Match"))
o:value("1", translate("Shortest Match"))

o = s:option(ListValue, "t_timeout_waiting_time", translate("[T] Timeout Waiting Time"))
o.default    = "0"
o:value("0", translate("Short Timer"))
o:value("1", translate("Long Timer"))

o = s:option(ListValue, "d_timeout_waiting_time", translate("[.] Timeout Waiting Time"))
o.default    = "0"
o:value("0", translate("Short Timer"))
o:value("1", translate("Long Timer"))

o = s:option(ListValue, "immediatly_digit", translate("Send End [#] on Immediate Dial"))
o.default    = "1"
o:value("0", translate("NO"))
o:value("1", translate("YES"))

o = s:option(Value, "offhook_start_digit_time", translate("No Dialing Time After Offhook"), translate("(1-20)Seconds"))
o.datatype   = "range(0, 20)"
o.default    = "15"

o = s:option(Value, "digit_time_long", translate("Long Timer"), translate("(1-20)Seconds"))
o.datatype   = "range(0, 20)"
o.default    = "15"

o = s:option(Value, "digit_time_short", translate("Short Timer"), translate("(1-10)Seconds"))
o.datatype   = "range(0, 10)"
o.default    = "3"

function m.on_after_apply(self,map)
    luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.DigitAttr')
end

return m 