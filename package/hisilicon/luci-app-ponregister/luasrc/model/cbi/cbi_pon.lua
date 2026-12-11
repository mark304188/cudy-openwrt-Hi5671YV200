m = Map("pon", "PON Register","On this page, you can enter the Loid or Password for registering the OLT.")
m.apply_on_parse = false

s = m:section(TypedSection, "RegInfo")
s.anonymous = true

o = s:option(ListValue, "mode", "Registration Mode:")
o:value("0", "password")
o:value("1", "loid")
o.default = "0"

o = s:option(Value, "pwd", "Password:")
o:depends("mode", "0")
o.password = true

o = s:option(Value, "loid", "LOID:")
o:depends("mode", "1")

o = s:option(Value, "loidpwd", "LoidPassword:")
o:depends("mode", "1")
o.password = true

function m.on_after_apply(self)
    luci.sys.exec("hi_ipc /etc/ipc/cm_commit -v path pon.RegInfo")
end

return m 