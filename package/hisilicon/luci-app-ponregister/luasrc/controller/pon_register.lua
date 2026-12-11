module("luci.controller.pon_register", package.seeall)

function index()
    entry({"admin", "network", "pon_register"}, cbi("cbi_pon"), "PON Register", 60)
end