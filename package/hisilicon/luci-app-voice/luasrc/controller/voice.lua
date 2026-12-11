
module("luci.controller.voice",package.seeall)
function index()
    entry({"admin", "network", "voice"}, firstchild(), _("VoIP"), 80).acl_depends = { "luci-app-voice" }
    entry({"admin", "network", "voice", "interface"}, view("voice/interface"), _("Interface"), 1)
    entry({"admin", "network", "voice", "protocol"}, cbi("voice/protocol"), _("Protocol"), 2)
    entry({"admin", "network", "voice", "server_set"}, cbi("voice/server_set"), _("Server-set"), 3)
    entry({"admin", "network", "voice", "user_set"}, cbi("voice/user_set"), _("User-set"), 4)
    entry({"admin", "network", "voice", "advanced"}, cbi("voice/advanced"), _("Advanced"), 5)
    entry({"admin", "network", "voice", "codec_set"}, cbi("voice/codec_set"), _("Codec"), 6)
    entry({"admin", "network", "voice", "service"}, cbi("voice/service"), _("IMS"), 7)
    entry({"admin", "network", "voice", "dial"}, cbi("voice/dial"), _("Dial-up"), 8)
    entry({"admin", "network", "voice", "fax"}, cbi("voice/fax"), _("Fax"), 9)
end
