'use strict';
'require view';
'require fs';
'require rpc';
'require validation';
'require ui';
'require form';
'require uci';

var isAddrStatic = {};

function handleBindMac(addr, mac) {
	uci.add('arplist', 'arprule', 'arp_' + addr.replace(/\./g, '_'))
	uci.set('arplist', 'arp_' + addr.replace(/\./g, '_'), 'ip', addr);
	uci.set('arplist', 'arp_' + addr.replace(/\./g, '_'), 'mac', mac);
	uci.save();
	ui.changes.apply();
}

async function getAddrStaticDict() {
	
	var existAddr = await fs.exec('/sbin/getArpIpList.sh');
	var existAddrNew = existAddr.stdout.split("\n");

	// del unbinded addr
	for (let addr in isAddrStatic) {
		if (!existAddrNew.includes(addr)) {
			isAddrStatic[addr] = false;
		}
	}

	// add binded addr
	for (let i = 0; i < existAddrNew.length; i++) {
		if (existAddrNew[i] != "") {
			isAddrStatic[existAddrNew[i]] = true;
		}
	}

	return;
}

function parseNeigh(s) {
	var lines = s.trim().split(/\n/),
		res = [];

	for (var i = 0; i < lines.length; i++) {
		var m = lines[i].match(/^([0-9a-f:.]+) (.+) (\S+)$/),
			addr = m ? m[1] : null,
			flags = m ? m[2].trim().split(/\s+/) : [],
			state = (m ? m[3] : null) || 'FAILED';

		if (!addr || state == 'FAILED' || addr.match(/^fe[89a-f][0-9a-f]:/))
			continue;

		for (var j = 0; j < flags.length; j += 2)
			flags[flags[j]] = flags[j + 1];

		if (!flags.lladdr)
			continue;

		if (isAddrStatic[addr] == undefined)
			isAddrStatic[addr] = false;

		res.push([
			addr,
			flags.lladdr.toUpperCase(),
			E('span', { 'class': 'ifacebadge' }, [ isAddrStatic[addr] ? _('Static') : _('Dynamic') ]),
			E('button', { 'class': isAddrStatic[addr] ? 'cbi-button cbi-button-negative' : 'cbi-button cbi-button-positive', 
			'click': isAddrStatic[addr] ? '' : L.bind(handleBindMac, this, addr, flags.lladdr.toUpperCase()),
			'disabled': isAddrStatic[addr] ? '' : null, }, 
			[ isAddrStatic[addr] ? _('Unbind') : _('Bind') ])
		]);
	}

	return res;
}

return view.extend({

	render: function() {
		var	m, s, o, s_rule, o_ip, o_mac;

		m = new form.Map('arplist', _(''));
		s = m.section(form.TypedSection, 'global', _('Arp List'), _('The IP and MAC of the connected device are displayed in the following table.'));
		s.anonymous = true;
		// dynamic table
		o = s.option(form.DummyValue, 'ipv4mac');
		o.load = function(section_id) {
			return Promise.all([
				L.resolveDefault(fs.exec('/sbin/ip', [ '-4', 'neigh', 'show' ]), {}).then(L.bind(function(data) {
					this.data = data;
				}, this)),
				L.resolveDefault(getAddrStaticDict(), {})
			]);
		};

		o.render = L.bind(function(view, section_id) {
			var ip4neigh = this.data.stdout || '';
		
			var neigh4tbl = E('table', { 'class': 'table' }, [
				E('tr', { 'class': 'tr table-titles' }, [
					E('th', { 'class': 'th' }, [ _('IP address') ]),
					E('th', { 'class': 'th' }, [ _('MAC address') ]),
					E('th', { 'class': 'th' }, [ _('Status') ]),
					E('th', { 'class': 'th cbi-section-actions' }, [ _('Bind MAC') ])
				])
			]);
			cbi_update_table(neigh4tbl, parseNeigh(ip4neigh), E('em', _('No entries available')));
			return E([], [ neigh4tbl ]);
		}, o, this);

		// Arp rule
		s_rule = m.section(form.GridSection, 'arprule', _('Arp Rules'), _('The bounded IP and MAC are displayed in the following table.'));
		s_rule.anonymous = true;
		s_rule.addremove = true;

		o_ip = s_rule.option(form.Value, 'ip', _('IP'), _('The device IP.'));
		o_ip.optional = false;
		o_ip.datatype = 'ip4addr';
		o_ip.placeholder = 'XX.XX.XX.XX';

		o_mac = s_rule.option(form.Value, 'mac', _('MAC'), _('The device MAC.'));
		o_mac.optional = false;
		o_mac.datatype = 'macaddr';
		o_mac.placeholder = 'XX:XX:XX:XX:XX:XX';
		o_mac.write = function(section_id, formvalue) {
			if (formvalue) {
				formvalue = formvalue.toUpperCase();
			}
			return this.super('write', [section_id, formvalue]);
		};

		return m.render();
	}

});
