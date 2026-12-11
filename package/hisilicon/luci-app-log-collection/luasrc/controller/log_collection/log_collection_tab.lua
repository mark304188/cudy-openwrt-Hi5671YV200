--Support: luci-app-log-collection

module("luci.controller.log_collection.log_collection_tab", package.seeall)

function index()
	entry({"admin", "status", "logs", "dbglog"}, form("log_collection_module/log_collection",{hideapplybtn=true, hidesavebtn=true, hideresetbtn=true}), _("Debug Log"), 90)
end
