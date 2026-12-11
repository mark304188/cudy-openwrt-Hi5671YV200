
local ucim = require "luci.model.uci"
local uci = ucim.cursor()

m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "Codec")
s.template = "cbi/tblsection"
s.anonymous = true

o = s:option(Flag, "switch", translate("Enable Switch"))
o.default   = true

o = s:option(DummyValue, "codec_type", translate("Codec Type"))
o.default = "G.711A"

o = s:option(Value, "packetization_period", translate("RTP Packetization Period(ms)"))
o.default = "20"

o = s:option(Value, "priority", translate("Encoding priority(1-4)"))
o.default = "1"

function m.on_after_apply(self,map)
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.Codec_1')
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.Codec_2')
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.Codec_3')
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.Codec_4')
end

return m
