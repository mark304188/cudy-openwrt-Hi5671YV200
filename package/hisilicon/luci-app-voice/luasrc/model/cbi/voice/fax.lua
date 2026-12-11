local ucim = require "luci.model.uci"
local uci = ucim.cursor()

m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "FaxAttr")
s.anonymous  = true

o = s:option(ListValue, "fax_mode", translate("Fax Mode"))
o.default     = "0"
o:value("0", translate("T.30 Fax"))
o:value("1", translate("T.38 Fax"))

o = s:option(ListValue, "fax_control_type", translate("T.30 Fax Negotiation Mode"))
o.default     = "0"
o:value("0", translate("Full Control"))
o:value("1", translate("Auto Negotiation"))

o = s:option(ListValue, "encoding", translate("Fax Codec Type"))
o.default     = "0"
o:depends("fax_mode", "0")
o:value("0", translate("G711A"))
o:value("1", translate("G711U"))

o = s:option(ListValue, "pt_type", translate("Fax PT Type"))
o.default     = "0"
o:depends("fax_mode", "0")
o:value("0", translate("Static PT"))
o:value("1", translate("Dynamic PT"))

o = s:option(Value, "pt", translate("Dynamic PT Configuration"), translate("(96~127)"))
o.default     = "96"
o:depends("pt_type", "1")
o.datatype    = "range(96, 127)"

function m.on_after_apply(self,map)
    luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.FaxAttr')
end

return m
