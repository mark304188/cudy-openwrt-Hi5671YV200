local ucim = require"luci.model.uci"
local uci = ucim.cursor()
m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "Protocol")
s.anonymous = true

o = s:option(ListValue, "protocol", translate("Voice Protocol"))
o:value("0", translate("IMS"))
o:value("1", translate("Softswitch"))
o.default     = "1"

function m.on_after_apply(self,map)
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.Procotol')
end

return m