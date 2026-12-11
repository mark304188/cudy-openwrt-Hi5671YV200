
local ucim = require "luci.model.uci"
local uci = ucim.cursor()

m = Map("voice")
m.apply_on_parse = false

s = m:section(TypedSection, "SipUserInfo")
s.anonymous = true
s.template = "cbi/tblsection"

o = s:option(DummyValue, "id", translate("Line ID"))
o.default = "1"

o = s:option(Value, "number_url", translate("Phone number"))


o = s:option(Value, "auth_username", translate("User name"))

o = s:option(Value, "auth_pwd", translate("Password"))
o.password = true

o = s:option(Flag, "enable", translate("Enable"))
o.default = "0"

luci.sys.exec('hi_ipc /etc/ipc/cm_update -v path voice.RegStatus')
o = s:option(DummyValue, "line_status", translate("Line Status"))

function o.cfgvalue(self, section)
   local status=luci.sys.exec("cat /tmp/voice/reg_status")
   status = string.gsub(status, "[\r\n]+", "")
   if status == "0"  then
      return "Config not finished"
   elseif status == "1"  then
      return "Config disable"
   elseif status == "2"  then
      return "Registering"
   elseif status == "3"  then
      return "Reg success"
   elseif status == "4"  then
      return "Reg failed"
   end
end

function m.on_after_apply(self,map)
   luci.sys.exec('hi_ipc /etc/ipc/cm_commit -v path voice.SipUserInfo')
end


return m
