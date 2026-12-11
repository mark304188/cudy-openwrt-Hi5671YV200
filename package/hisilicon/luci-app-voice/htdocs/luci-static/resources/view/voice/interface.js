'use strict';
'require view';
'require form';
'require fs';
'require ui';
'require tools.widgets as widgets';

return view.extend({
	handleSaveApply: function(ev, mode) {
		return this.handleSave(ev).then(function() {
			classes.ui.changes.apply(mode == '0');
			var changes = ui.changes.changes;
			var dev = {};
			if (L.isObject(changes) && Array.isArray(changes.voice)) {
				dev = changes.voice[0][3];
				fs.exec('/usr/bin/voice_set_interface.sh', [ dev ]);
			}
		});
	},

	render: function () {
		var m, s, o;

		m = new form.Map('voice');

		s = m.section(form.TypedSection, 'interface');
		s.anonymous = true;

		o = s.option(widgets.NetworkSelect, 'device', _('Interface Type'));
		o.nocreate = true;
		o.rmempty = false;

		return m.render();
	}
});
