'use strict';
'require view';
'require fs';
'require uci';
'require form';
'require rpc';
'require ui';
'require poll';

function secToTime(data) {
    var Day = parseInt(data / 86400);
    var Hour = parseInt((data - Day * 86400) / 3600);
    var Min = parseInt((data - Day * 86400 - Hour * 3600) / 60);
    var Sec = parseInt((data - Day * 86400 - Hour * 3600 - Min * 60));
    var Str = Day + 'days ' + Hour + 'hours ' + Min + 'minutes ' + Sec + 'seconds';
    return Str;
}

function topoCreate(tab, data) {
    var imageArr = ["router.png", "ap.png", "wireless.png", "wired.png", "phone.png", "tv.png", "internet.png", "telephone.png", "pad.png", "pc.png", "wireless_ap.png"];

    document.getElementById('container.easymesh.easymesh_default.topology').appendChild(tab);
    const topologyChart = echarts.init(document.getElementById('topoStructure'));   
    topologyChart.showLoading();
    topologyChart.hideLoading();

    var str;
    var option = {
        tooltip: {
            trigger: 'item',
            triggerOn: 'mousemove',
            width: 100,
            formatter: function(data, data1) {
                if (data.data.dev_role == '0' && data.data.active_time) {
                    return str = "Role: " + "Controller" + "<br />" +
                        "Online Time:  " + secToTime(data.data.active_time);
                } else if (data.data.dev_role && data.data.active_time) {
                    var bhtype = "";
                    if (data.data.bhtype == '0') {
                        bhtype = "wired";
                    } else if (data.data.bhtype == '1') {
                        bhtype = "2.4G";
                    } else {
                        bhtype = "5G";
                    }
                    return str = "Role: " + "Agent" + "<br />" +
                        "Online Time:  " + secToTime(data.data.active_time) + "<br />" +
                        "Uplink Rate: " + data.data.uplink_rate + " Mbps" + "<br />" +
                        "Downlink Rate: " + data.data.downlink_rate + " Mbps" + "<br />" +
                        "Backhaul Type: " + bhtype + "<br />" +
                        "Backhaul MAC: " + data.data.bhalmac;
                } else {
                    if (data.data.association_time) {
                        return str = "MAC: " + data.data.client_mac + '<br />' +
                        "Online Time: " + secToTime(data.data.association_time) + "<br />" +
                        "Uplink Rate: " + data.data.uplinkRate + " Mbps" + "<br />" +
                        "Downlink Rate: " + data.data.downlinkRate + " Mbps" + "<br />" +
                        "RSSI: " + data.data.rssi + "<br />" +
                        "BSSID: " + data.data.bssid + "<br />" + 
                        "Radio: " + data.data.radio_id + "<br />";
                    } else {
                        return data.name;
                    }
                }
            }
        },
        series: [{
            type: 'tree',
            data: [data],
            top: '10%',
            left: '10%',
            bottom: '10%',
            right: '20%',
            symbolSize: [35, 35],
            layout: 'orthogonal',
            orient: 'LR',
            edgeShape: 'polyline',
            symbol: function(data, data1) {
                if (data1 && data1.data && (data1.data.dev_role == "0")) {
                        return "image://" + L.resource('images/' + imageArr[0]);
                } else if (data1 && data1.data && data1.data.dev_role) {
                    if (data1.data.dev_role == "1") {
                        if (data1.data.uplink_type == "0" || data1.data.uplink_type == "1" || data1.data.uplink_type == "2") {
                            return "image://" + L.resource('images/' + imageArr[1]);
                        } else {
                            return "image://" + L.resource('images/' + imageArr[10]);
                        }
                    } else if (data1.data.dev_role == "2") {
                        return "image://" + L.resource('images/' + imageArr[2]);
                    } else if (data1.data.dev_role == "3") {
                        return "image://" + L.resource('images/' + imageArr[3]);
                    } else {
                        return "image://" + L.resource('images/' + imageArr[9]);
                    }
                } else if (data1 && data1.data && data1.data.connect_type) {
                    if (data1.data.connect_type == "0") {
                        return "image://" + L.resource('images/' + imageArr[7]);
                    } else if (data1.data.connect_type == "1") {
                        return "image://" + L.resource('images/' + imageArr[9]);
                    } else {
                        return "image://" + L.resource('images/' + imageArr[9]);
                    }
                }
                else {
                    return "image://" + L.resource('images/' + imageArr[9]);
                }
            },
            label: {
                position: ['-50%', '100%'],
                verticalAlign: 'middle',
                align: 'left',
                fontSize: 12
            },

            leaves: {
                label: {
                    position: ['-180%', '100%'],
                    position: 'right',
                    verticalAlign: 'middle',
                    align: 'left',
                    fontSize: 12
                }
            },
            borderType: 'dotted',
            expandAndCollapse: false,
            animationDuration: 550,
            animationDurationUpdate: 750,
            initialTreeDepth: null
        }]
    };
    topologyChart.setOption(option);
}

async function topoData(data) {
    if (data.al_mac_addr && data.active_time && (data.dev_role || data.dev_role == "0")) {
        data.name = "MAC: " + data.al_mac_addr;
    }
    for (var i in data) {
        if (i == "children") {
            for (var j = 0; j < data[i].length; j++) {
                if (data[i][j].dev_role == "1") {
                    var datav = {};
		            var mac = {};
		            mac.al_mac = data[i][j].al_mac_addr;

                    var res = await fs.exec('/bin/ubus', ['call', 'em.client_show', 'get', JSON.stringify(mac)]);
					try {
						datav = JSON.parse(res.stdout);
					} catch(e) {
						ui.addNotification(null, E('p', _('Failed to get the client data.').format(e.message)));
					}

                    if (datav.query_result == "0") {
                        ui.addNotification(null, E('p', _('Networking is in progress. Please query client later.')), 'error');
                        return;
                    }

                    if (!data[i][j].children) {
                        data[i][j].children = [];
                    }

                    var wirelessList = { "dev_role": "2", "children": [], name: "wireless" };
                    for (var k = 0; k < datav.client_list.length; k++) {
                        datav.client_list[k].name = "MAC: " + datav.client_list[k].client_mac;
                        datav.client_list[k].connect_type = "0";
                        wirelessList.children.push(datav.client_list[k]);
                    }
                    data[i][j].children.push(wirelessList);

                    var wiredList = { "dev_role": "3", "children": [], name: "wired" };
                    for (var l = 0; l < data[i][j].non_i1905_nb_list.length; l++) {
                        data[i][j].non_i1905_nb_list[l].name = "MAC: " + data[i][j].non_i1905_nb_list[l].nb_intf_mac;
                        data[i][j].non_i1905_nb_list[l].connect_type = "1";
                        wiredList.children.push(data[i][j].non_i1905_nb_list[l]);
                    }
                    data[i][j].children.push(wiredList);
                }
                await topoData(data[i][j])
            }
        }
    }
    return data;
}

async function init_EasyMesh_Status_set(tab, topologydata) {
    if (topologydata.query_result == "0") {
        ui.addNotification(null, E('p', _('Networking is in progress. Please query later.')), 'error');
        return;
    }
    var easymeshtopoData = await topoData(topologydata);
    topoCreate(tab, easymeshtopoData);
}

return view.extend({
    render: async function() {
        var state = await fs.exec('/bin/ls', ['/etc/rc.d/S97hsan_easymesh']);
        if (state.code != 0) {
            ui.addNotification(null, E('p', _('easymesh is disabled.')), 'error');
            return;
        }
        var m, s, o;

        m = new form.Map('easymesh', _('EasyMesh'));
        m.anonymous = true;

        s = m.section(form.TypedSection, 'easymesh');
        s.anonymous = true;

        s.tab('mesh', _('Mesh Settings'), _('Enable or disable EasyMesh and set the Mesh mode on this page.'));
        s.tab('networking', _('Networking Settings'), _('Configure the networking frequency band on this page. And click [Save & Apply] to start the networking.'));
        s.tab('topology', _('Topology View'));
        s.tab('backhaul', _('Backhaul Network'), _('View and set the backhaul features of EasyMesh on this page.'));
        s.tab('roaming', _('Roaming Policy'), _('View and set roaming policies on this page.'));
		s.tab('system', _('System'));

        o = s.taboption('mesh', form.ListValue, 'mesh_mode', _('Mesh mode'));
        o.value('0', 'primary route');
        o.value('1', 'slave route');
        o.value('2', 'primary/slave adaptation');
        o.default = '0';

        o = s.taboption('mesh', form.ListValue, 'mesh_switch', _('Mesh switch'));
        o.value('1', 'on');
        o.value('0', 'off');
        o.default = '0';

        o = s.taboption('mesh', form.DummyValue, 'emps_launch_status', _('Current process status'));
        o.cfgvalue = async function() {
            var status_data = {};
            var res = await fs.exec('/bin/ubus', ['call', 'em.emps_launch_status', 'get']);
			try {
				status_data = JSON.parse(res.stdout); 
			} catch(e) {
				ui.addNotification(null, E('p', _('Failed to get the process status.').format(e.message)));
			}
            if (status_data.emps_launch_status == "0")
                return _('preparing');
            else if (status_data.emps_launch_status == "1")
                return _('not started');
            else if (status_data.emps_launch_status == "2")
                return _('starting');
            else if (status_data.emps_launch_status == "3")
                return _('running');
            else
                return _('failed to start, please try again');
        };

        o = s.taboption('networking', form.ListValue, 'mesh_band', _('Networking Frequency Band'));
        o.depends('mesh_switch', '1');
        o.value('0', '2.4G');
        o.value('1', '5G');
        o.default = '0';

        o = s.taboption('networking', form.DummyValue, 'mode', _(' Current Mesh Mode'));
        o.cfgvalue = function() {
            var mesh_mode = uci.get('easymesh', 'easymesh_default', 'mesh_mode');
            if (mesh_mode == '0')
                return _('primary route');
            else if (mesh_mode == '1')
                return _('slave route');
            else
                return _('primary/slave adaptation');
        };

        o = s.taboption('networking', form.ListValue, 'wps_type_select', _('Networking method'));
        o.depends('mesh_mode', '0');
        o.value('0', 'local unit network');
        o.value('1', 'subordinate router networking');
        o.default = '0';

        o = s.taboption('networking', form.Value, 'ap_bssid', _('BSSID'), _('Valid MAC address: XX:XX:XX:XX:XX:XX'));
        o.depends('wps_type_select', '1');
        o.datatype = 'macaddr';

        o = s.taboption('networking', form.Button, 'set_network', _('Start the networking'));
        o.onclick = L.bind(function(ev) {
            fs.exec('/etc/init.d/hsan_easymesh', [ 'reload', 'networking' ]);
            ui.addNotification(null, E('p', _('Triggered networking.')), 'info');
        }, this);

        o = s.taboption('networking', form.DummyValue, 'wps_status', _('Current WPS status'));
        o.cfgvalue = async function() {
            var status_data = {};
            var res = await fs.exec('/bin/ubus', ['call', 'em.wps_status', 'get']);
			try {
				status_data = JSON.parse(res.stdout); 
			} catch(e) {
				ui.addNotification(null, E('p', _('Failed to get the WPS status.').format(e.message)));
			}
            if (status_data.wps_status == "0")
                return _('preparing');
            else if (status_data.wps_status == "1")
                return _('not started');
            else if (status_data.wps_status == "3")
                return _('running');
            else if (status_data.wps_status == "4")
                return _('success');
            else if (status_data.wps_status == "6")
                return _('timeout');
            else
                return _('failed, please try again');
        };

        o = s.taboption('topology', form.DummyValue, 'view_topology', _('Show the network topology of EasyMesh on this page.'));
        o.rawhtml  = true;

        o = s.taboption('backhaul', form.ListValue, 'should_send_bh', _('Independent Backhaul Network Selection'));
        o.value('1', '2.4G and 5G');
        o.value('2', 'only 2.4G');
        o.value('3', 'only 5G');
        o.default = '1';

        o = s.taboption('backhaul', form.ListValue, 'bh_hidden', _('Hidden independent backhaul SSID'));
        o.value('1', 'hide');
        o.value('0', 'show');
        o.default = '1';

        o = s.taboption('backhaul', form.Value, 'bh_ssid', _('Independent backhaul SSID'));

        o = s.taboption('backhaul', form.Value, 'bh_key', _('Independent backhaul password'));
        o.password = true;

        o = s.taboption('roaming', form.Value, 'low_rssi_2g', _('2.4G weak signal threshold'), _('(Unit:dbm, parameter range:-110 ~ -40)'));
        o.default = -73;
        o.datatype = 'range(-110, -40)';

        o = s.taboption('roaming', form.Value, 'low_rssi_5g', _('5G weak signal threshold'), _('(Unit:dbm, parameter range:-110 ~ -40)'));
        o.default = -73;
        o.datatype = 'range(-110, -40)';

        o = s.taboption('roaming', form.ListValue, 'roaming_mode', _('Roaming control mode'));
        o.value('0', 'Controller initiated steering mandate');
        o.value('1', 'Controller initiated steering opportunity');
        o.value('2', 'Agent initiated RCPI-based steering');
        o.default = '0';

        o = s.taboption('roaming', form.Value, 'mandate_roam_sta', _('STA MAC'));
        o.datatype = 'macaddr';

        o = s.taboption('roaming', form.Value, 'mandate_roam_bss', _('Target BSS'));
        o.datatype = 'macaddr';

        o = s.taboption('system', form.Button, 'clear_config', _('Clear EasyMesh configurations'),
                        _('Restoring EasyMesh to the Default Configuration.'));
        o.inputstyle = 'action important';
        o.inputtitle = _('Perform');
        o.onclick = L.bind(function(ev) {
            fs.exec('/usr/bin/easymesh_restore.sh');
        }, this);

        var tab = E('div', {
            'class': 'tab-container', 
            'id': 'topoStructure', 
            'style': 'width:100%;height:650px;border:1px solid #000;background:#fff'
        });

        poll.add(async function () {
            let parent = document.getElementById('container.easymesh.easymesh_default.topology');
            if (parent && (parent.getAttribute('data-tab-active') == 'true')) {
                parent.addEventListener('cbi-tab-active', L.bind(async function() {
                    var topologydata = {};
                    var res = await fs.exec('/bin/ubus', ['call', 'em.topology_show', 'get']);
					try {
						topologydata = JSON.parse(res.stdout); 
					} catch(e) {
						ui.addNotification(null, E('p', _('Failed to get the topology data.').format(e.message)));
					}
                    init_EasyMesh_Status_set(tab, topologydata);
                }, this));

		        var topologyInfo = {};
                var res = await fs.exec('/bin/ubus', ['call', 'em.topology_show', 'get']);
				try {
					topologyInfo = JSON.parse(res.stdout); 
				} catch(e) {
					ui.addNotification(null, E('p', _('Failed to get the topology data.').format(e.message)));
				}
                init_EasyMesh_Status_set(tab, topologyInfo); 
                poll.stop();
            }}, 1);

        return m.render();
    }
});
