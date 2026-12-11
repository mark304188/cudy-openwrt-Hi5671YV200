--Support: luci-app-log-collection

local os    = require "os"
local fs    = require "nixio.fs"
local dl, ul

--Remove the spaces in the string                                                      
function trim(str)                                                                     
	return (string.gsub(str, "%s+", ""))                                                               
end  

function IsIniFile(name)
	name = name or ""
	if #name <= 4 then
		return false
	end
	local ext = string.lower(string.sub(name, -4, -1))
	return ext == ".ini"
end

function IsCalFile(name)
	name = name or ""
	if #name <= 4 then
		return false
	end
	local ext = string.lower(string.sub(name, -4, -1))
	return ext == ".cal"
end

--SimpleForm for Download Logs
dl = SimpleForm("download", translate("Download"), nil)
dl.reset = false
dl.submit = false
sdl = dl:section(SimpleSection, "", translate("Download file include system log, kernel log and soc+wifi log."))
sdlo = sdl:option(FileUpload, "")
sdlo.template = "log_collection_module/download_component"
dm = sdl:option(DummyValue, "", nil)
dm.template = "log_collection_module/dummy_dvalue"

--SimpleForm for Update WiFi Configuration
upload_path = "/tmp/upload/"
ul = SimpleForm("upload", translate("Upload"), nil)
ul.reset = false
ul.submit = false
sul = ul:section(SimpleSection, "", translate("Upload Wi-Fi Files."))

sulo_config = sul:option(FileUpload, "")
sulo_config.template = "log_collection_module/config_btn"
sulo_calib = sul:option(FileUpload, "")
sulo_calib.template = "log_collection_module/calib_btn"

um = sul:option(DummyValue, "", nil)
um.template = "log_collection_module/dummy_dvalue"

function Download()
	local sPath, sFile, fd, block
	luci.sys.exec("mkdir -p /tmp/debuglog")
	luci.sys.exec("logread > /tmp/debuglog/system.log")
	luci.sys.exec("dmesg > /tmp/debuglog/kernel.log")
	luci.sys.exec("hdb info dump && mv /tmp/hdb_info_* /tmp/debuglog/")
	luci.sys.exec("cd /tmp && tar -czf DebugLog.tar.gz ./debuglog && cd -")
	sPath = "/tmp/DebugLog.tar.gz"
	sFile = "DebugLog_" .. os.date("%Y%m%d%H%M%S", fs.stat(sPath, "mtime")) .. ".tar.gz"
	fd = nixio.open(sPath, "r")
	if not fd then
		dm.value = translate("Failed to dump logs.")
		return
	end
	dm.value = translate("Get file success.")
	luci.http.header('Content-Disposition', 'attachment; filename="%s"' % {sFile})
	luci.http.prepare_content("application/octet-stream")
	while true do
		block = fd:read(nixio.const.buffersize)
		if (not block) or (#block ==0) then
			break
		else
			luci.http.write(block)
		end
	end
	fd:close()
	luci.http.close()
	luci.sys.exec("rm -rf /tmp/debuglog /tmp/DebugLog.tar.gz")
end

local dir, fd
dir = upload_path
fs.remove(dir)
fs.mkdir(dir)
luci.http.setfilehandler(
	function(meta, chunk, eof)
	if not fd then
		if not meta then 
			return 
		end
		if meta and chunk then 
			if (IsIniFile(meta.file) and luci.http.formvalue("act_config") == "update")
				or (IsCalFile(meta.file) and luci.http.formvalue("act_calib") == "update") then
				fd = nixio.open(dir .. meta.file, "w")
			end
		end
		if not fd then
			um.value = translate("The file to be uploaded is incorrect.")
			return
		end
	end
	if chunk and fd then
		fd:write(chunk)
	end
	if eof and fd then
		fd:close()
		fd = nil
		if IsCalFile(meta.file) then
			luci.sys.exec("logger Upoload Wi-Fi Calibration File")
			luci.sys.exec(string.format('cp -f ' .. upload_path .. '%s /usr/local/factory/', meta.file))
			luci.sys.exec("rm -rf /usr/local/factory/*.kv")
			um.value = translate("The file ") .. trim(meta.file) .. translate(" is uploaded successfully and will take effect after the device is restarted.")
		elseif IsIniFile(meta.file) then
			luci.sys.exec("logger Upoload Wi-Fi Configuration File")
			luci.sys.exec(string.format('cp -f ' .. upload_path .. '%s /lib/firmware/hi_wifi/', meta.file))
			luci.sys.exec("rm -rf /usr/local/factory/*.kv")
			um.value = translate("The file ") .. trim(meta.file) .. translate(" is uploaded successfully and will take effect after the device is restarted.")
		end
		luci.sys.exec(string.format('rm -f ' .. upload_path .. '*'))
	end
end
)

if luci.http.formvalue("act_calib") == "update" then
	if #luci.http.formvalue("ulfile_calib") <=0 then
		um.value = translate("No file is specified to be uploaded.")
	end
elseif luci.http.formvalue("act_config") == "update" then
	if #luci.http.formvalue("ulfile_config") <=0 then
		um.value = translate("No file is specified to be uploaded.")
	end
elseif luci.http.formvalue("download") then
	Download()
end

return dl, ul
