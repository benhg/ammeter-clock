import os,sys,time,unittest
from pathlib import Path
from unittest.mock import patch
os.environ.setdefault('QT_QPA_PLATFORM','offscreen')
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/clock_setup'))
from PySide6 import QtWidgets,QtCore,QtTest
import native_app

class Device:
    def __init__(self):
        self.serial=None;self.port=None;self.busy=False;self.commands=[];self.job={'state':'idle','log':''};self.available=True
        import threading
        self.lock=threading.RLock()
        self.s=dict(board='uno-r4-wifi',firmware='0.5.0',epoch=1793241000,local_epoch=1793215800,time_valid=True,source='ntp',manual_override=False,wifi_supported=True,wifi_scan_supported=True,wifi_scan_disconnect_supported=True,timezone_supported=True,test_duration_supported=True,timezone_name="America/Los_Angeles",wifi_connected=True,enabled=True,dac_ready=True,cal_active=False,seconds_enabled=False,offset=-480,dst=1,hour_scale=3719,minute_scale=3413,second_scale=3360)
    def boards(self):return [dict(port='test',name='Test R4',board='uno-r4-wifi',recognized=True)] if self.available else []
    def connect(self,port):self.serial=True;self.port=port;return dict(self.s)
    def close(self):self.serial=None;self.port=None
    def set_timezone(self,name):self.commands.append(dict(action="timezone",name=name));self.s["timezone_name"]=name;return dict(self.s)
    def scan_networks(self):return [dict(ssid='Test WiFi',rssi=-40,open=False),dict(ssid='Open WiFi',rssi=-60,open=True)]
    def command(self,data):
        self.commands.append(data)
        if data['action']=='time':
            offset=self.s['local_epoch']-self.s['epoch'];self.s.update(epoch=data['epoch'],local_epoch=data['epoch']+offset,time_valid=True,manual_override=True,source='usb')
        if data['action']=='calibration':
            op=data['operation']
            if op=='begin':self.original=dict(self.s);self.s.update(cal_active=True,draft_hour=3719,draft_minute=3413,draft_second=3360,draft_seconds_enabled=data['seconds'])
            if op=='target':self.s.update(cal_hour=data['hour'],cal_minute=data['minute'],cal_second=data['second'])
            if op=='scale':self.s.update(draft_hour=data['hour'],draft_minute=data['minute'],draft_second=data['second'])
            if op=='cancel':self.s=dict(self.original)
            if op=='save':self.s.update(cal_active=False,hour_scale=self.s['draft_hour'],minute_scale=self.s['draft_minute'])
        return dict(self.s)
    def flash(self,port,board):self.commands.append(('flash',port,board));self.close();self.job={'state':'done','log':'Installed'};return {}
    def job_state(self):return dict(self.job)

class NativeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):cls.qt=QtWidgets.QApplication.instance() or QtWidgets.QApplication([])
    def setUp(self):self.device=Device();self.w=native_app.Window(self.device,auto_refresh=False);self.w.timer.stop();self.w.clock_timer.stop();self.w.job_timer.stop()
    def tearDown(self):self.w.state=None;self.w.close();self.qt.processEvents()
    def wait(self):
        until=time.monotonic()+3
        while self.w.working and time.monotonic()<until:self.qt.processEvents();time.sleep(.005)
        self.assertFalse(self.w.working)
    def click(self,w):w.click();self.wait()
    def connect(self):self.w.refresh();self.wait();self.click(self.w.connect_btn)
    def test_product_identity_and_icon(self):
        self.assertEqual(self.w.windowTitle(), "Ammeter Clock")
        self.assertFalse(self.w.windowIcon().pixmap(32,32).isNull())

    def test_wifi_update_guides_reconnect_and_blocks_normal_upload(self):
        self.connect()
        self.device.wifi_pending=None
        def update(port,retrying=False):
            self.device.commands.append(('wifi_update',port,retrying));self.device.close()
            self.device.wifi_pending={'port':'test'}
            self.device.job={'state':'reconnect','log':'Unplug and reconnect'}
        def restore(power_cycled=False):
            self.assertTrue(power_cycled)
            self.device.commands.append(('restore',));self.device.wifi_pending=None
            self.device.job={'state':'done','log':'Restored and verified'}
        self.device.update_wifi=update;self.device.restore_clock=restore
        with patch.object(QtWidgets.QMessageBox,'question',return_value=QtWidgets.QMessageBox.Yes):
            self.click(self.w.wifi_update_btn);self.w.poll_job()
            self.assertTrue(self.w.wifi_restore_btn.isVisibleTo(self.w.flash_page))
            self.assertFalse(self.w.flash_btn.isEnabled());self.assertFalse(self.w.connect_btn.isEnabled())
            self.assertIn('Unplug',self.w.notice.text())
            self.click(self.w.wifi_restore_btn);self.w.poll_job();self.wait()
        self.assertIsNone(self.device.wifi_pending);self.assertIn(('restore',),self.device.commands)
        self.assertIn('Connected',self.w.connection.text())

    def test_connect_without_upload_and_password_toggle(self):
        with patch('socket.socket',side_effect=AssertionError('No server permitted')):
            self.connect()
        self.assertIn('Connected',self.w.connection.text());self.assertFalse(self.device.commands)
        self.w.password.setText('a password');self.w.show_password.setChecked(True)
        self.assertEqual(self.w.password.echoMode(),QtWidgets.QLineEdit.Normal)
        self.w.show_password.setChecked(False);self.assertEqual(self.w.password.echoMode(),QtWidgets.QLineEdit.Password)
        self.click(self.w.scan_btn);self.assertEqual(self.w.ssid.count(),2)
        self.w.ssid.setCurrentIndex(1);self.w.ssid.activated.emit(1);self.assertTrue(self.w.open_network.isChecked())
        self.click(self.w.wifi_save);self.assertEqual(self.device.commands[-2],dict(action='wifi',ssid='Open WiFi',password=''));self.assertEqual(self.device.commands[-1],dict(action='sync'))
    def test_wizard(self):
        self.connect();self.click(self.w.cal_start);self.assertTrue(self.w.state['cal_active']);self.assertIn('All outputs are zero',self.w.cal_text.text())
        self.click(self.w.next);self.assertEqual(self.device.commands[-1]['hour'],12)
        self.click(self.w.lower);self.assertEqual(self.w.state['draft_hour'],3694)
        self.click(self.w.next);self.click(self.w.next);self.assertTrue(self.w.verify.isHidden()==False)
        self.w.hold_m.setValue(47);self.click(self.w.hold_btn);self.assertEqual(self.device.commands[-1]['minute'],47)
        self.w.sweep_seconds.setValue(10);self.click(self.w.sweep_btn);self.assertEqual(self.device.commands[-1]['operation'],'sweep');self.assertEqual(self.device.commands[-1]['duration'],10)
        self.click(self.w.save);self.assertFalse(self.w.state['cal_active']);self.assertEqual(self.w.state['hour_scale'],3694)
        self.click(self.w.cal_start);self.click(self.w.cancel);self.assertFalse(self.w.state['cal_active'])
    def test_first_time_install_is_separate(self):
        self.w.refresh();self.wait();self.assertTrue(self.w.connect_btn.isEnabled());self.assertTrue(self.w.flash_btn.isEnabled());self.assertIsNone(self.w.state)
        with patch.object(QtWidgets.QMessageBox,'question',return_value=QtWidgets.QMessageBox.Yes):self.click(self.w.flash_btn)
        self.assertEqual(self.device.commands[-1],('flash','test','uno-r4-wifi'));self.w.poll_job();self.wait();self.assertIn('Refresh USB',self.w.notice.text())

    def test_clock_time_editor_has_room_for_large_font(self):
        self.connect();self.w.show();self.qt.processEvents()
        editor=self.w.clock.lineEdit();metrics=editor.fontMetrics()
        widest=6*max(metrics.horizontalAdvance(str(i)) for i in range(10))+2*metrics.horizontalAdvance(':')
        self.assertGreaterEqual(editor.contentsRect().height(),metrics.height())
        self.assertGreaterEqual(editor.contentsRect().width(),widest)
        self.assertGreaterEqual(self.w.clock.minimumHeight(),metrics.height()+16)
        self.assertEqual(self.w.clock.displayFormat(),'HH:mm:ss')

    def test_flash_disconnects_and_reconnects_after_port_reappears(self):
        self.connect()
        with patch.object(QtWidgets.QMessageBox,'question',return_value=QtWidgets.QMessageBox.Yes):
            self.click(self.w.flash_btn)
        self.assertIsNone(self.w.state);self.assertIsNone(self.device.serial)
        self.assertIn('Disconnected',self.w.connection.text())
        self.device.available=False;self.w.poll_job();self.wait()
        self.assertEqual(self.w.connection.text(),'Disconnected')
        self.assertTrue(self.w.clock.isHidden());self.assertFalse(self.w.disconnect_btn.isEnabled())
        self.assertFalse(self.w.connect_btn.isEnabled());self.assertTrue(self.w.refresh_btn.isEnabled())
        self.device.available=True;self.click(self.w.refresh_btn)
        self.assertTrue(self.w.connect_btn.isEnabled());self.assertEqual(self.w.connection.text(),'Disconnected')
        self.click(self.w.connect_btn);self.assertIn('Connected',self.w.connection.text())

    def test_refresh_detects_missing_connected_port(self):
        self.connect();self.device.available=False;self.click(self.w.refresh_btn)
        self.assertIsNone(self.w.state);self.assertIsNone(self.device.serial)
        self.assertEqual(self.w.connection.text(),'USB disconnected')
        self.assertFalse(self.w.connect_btn.isEnabled());self.assertFalse(self.w.disconnect_btn.isEnabled())
        self.device.available=True;self.click(self.w.refresh_btn);self.click(self.w.connect_btn)
        self.assertIn('Connected',self.w.connection.text())

    def test_failed_post_flash_action_releases_serial(self):
        self.device.s['wifi_scan_disconnect_supported']=False;self.connect()
        with patch.object(QtWidgets.QMessageBox,'question',return_value=QtWidgets.QMessageBox.Yes):self.click(self.w.scan_btn)
        self.w.poll_job();self.wait()
        self.assertIsNone(self.w.state);self.assertIsNone(self.device.serial)
        self.assertIn('Update did not enable Wi-Fi scanning',self.w.notice.text())
        self.assertTrue(self.w.refresh_btn.isEnabled());self.click(self.w.refresh_btn)
        self.assertTrue(self.w.connect_btn.isEnabled())
    def test_connect_failure_points_to_install_panel(self):
        self.w.refresh();self.wait()
        def unavailable(_):raise RuntimeError('No clock reply. Install firmware first.')
        self.device.connect=unavailable;self.click(self.w.connect_btn)
        self.assertEqual(self.w.tabs.currentWidget(),self.w.flash_page)
        self.assertIn('No clock reply',self.w.notice.text())

    def test_usb_loss_during_calibration_resets_ui_and_allows_reconnect(self):
        self.connect();self.click(self.w.cal_start)
        original=self.device.command
        def lost(_):
            self.device.close()
            raise RuntimeError('USB connection lost')
        self.device.command=lost
        self.w.poll();self.wait()
        self.assertIsNone(self.w.state)
        self.assertFalse(self.w.working)
        self.assertTrue(self.w.cal_start.isHidden() or not self.w.cal_start.isEnabled())
        self.assertIn('Calibration cancellation could not be confirmed',self.w.notice.text())
        self.assertTrue(self.w.refresh_btn.isEnabled())
        self.device.command=original
        self.w.refresh();self.wait();self.click(self.w.connect_btn)
        self.assertIn('Connected',self.w.connection.text())
    def test_failed_cancel_still_disconnects(self):
        self.connect();self.click(self.w.cal_start)
        def fail(_):raise RuntimeError('Clock rejected cancellation')
        self.device.command=fail
        self.w.disconnect();self.wait()
        self.assertIsNone(self.device.serial);self.assertIsNone(self.w.state)
        self.assertTrue(self.w.refresh_btn.isEnabled())
    def test_flash_error_consumed_once_and_retry_available(self):
        self.connect()
        self.device.close()
        self.device.job={'state':'error','log':'Upload failed: unplugged'}
        self.w.after_flash=('scan',None)
        self.w.poll_job()
        self.assertIsNone(self.w.after_flash);self.assertIsNone(self.w.state)
        self.assertIn('failed',self.w.notice.text())
        self.assertTrue(self.w.refresh_btn.isEnabled())
        self.w.notice.setText('Retry requested');self.w.poll_job()
        self.assertEqual(self.w.notice.text(),'Retry requested')
    def test_old_firmware_manual_wifi_still_works(self):
        del self.device.s['wifi_scan_supported'];self.connect();self.assertTrue(self.w.scan_btn.isEnabled());self.assertIn('Update firmware',self.w.scan_btn.text());self.assertTrue(self.w.wifi_save.isEnabled())

    def test_ntp_resume_disabled_only_when_already_active(self):
        self.connect();self.assertFalse(self.w.sync_btn.isEnabled())
        self.w.render(dict(self.device.s,manual_override=True));self.assertTrue(self.w.sync_btn.isEnabled())
        self.w.render(dict(self.device.s,wifi_supported=False));self.assertFalse(self.w.sync_btn.isEnabled())

    def test_clock_ticks_without_usb_and_does_not_reset_each_poll(self):
        self.connect()
        with patch('native_app.time.monotonic',return_value=100):self.w.render(self.device.s,True)
        original=self.w.clock.text()
        with patch('native_app.time.monotonic',return_value=101):self.w.tick_clock()
        self.assertNotEqual(self.w.clock.text(),original)
        with patch('native_app.time.monotonic',return_value=101.4):self.w.render(dict(self.device.s,local_epoch=self.device.s['local_epoch']+1))
        self.assertEqual(self.w.clock_received,100)
        with patch('native_app.time.monotonic',return_value=102):self.w.tick_clock()
        self.assertEqual(self.w.clock.text(),time.strftime('%H:%M:%S',time.gmtime(self.device.s['local_epoch']+2)))
    def test_direct_time_entry_preserves_draft_and_saves_only_on_click(self):
        self.connect()
        self.assertTrue(self.w.manual_save.isHidden())
        self.w.show();self.qt.processEvents()
        self.w.clock.setFocus();self.w.clock.setSelectedSection(QtWidgets.QDateTimeEdit.HourSection)
        QtTest.QTest.keyClicks(self.w.clock,'13')
        self.w.clock.setSelectedSection(QtWidgets.QDateTimeEdit.MinuteSection)
        QtTest.QTest.keyClicks(self.w.clock,'41')
        self.w.clock.setSelectedSection(QtWidgets.QDateTimeEdit.MinuteSection)
        QtTest.QTest.keyClick(self.w.clock,QtCore.Qt.Key_Up)
        self.w.clock.setSelectedSection(QtWidgets.QDateTimeEdit.SecondSection)
        QtTest.QTest.keyClicks(self.w.clock,'15')
        self.assertEqual(self.w.clock.time(),QtCore.QTime(13,42,15))
        self.assertFalse(self.w.manual_save.isHidden())
        self.assertFalse(self.device.commands)
        self.w.tick_clock()
        self.w.render(dict(self.device.s,local_epoch=self.device.s['local_epoch']+1))
        self.assertEqual(self.w.clock.text(),'13:42:15')
        self.click(self.w.manual_save)
        expected=(1793215800//86400)*86400+13*3600+42*60+15+7*3600
        self.assertEqual(self.device.commands,[dict(action='time',epoch=expected)])
        self.assertEqual(self.device.s['local_epoch']%86400,13*3600+42*60+15)
        self.assertTrue(self.w.manual_save.isHidden())
        self.assertTrue(self.w.state['manual_override'])
        self.w.clock.setTime(QtCore.QTime(2,3,4));self.click(self.w.manual_cancel)
        self.assertEqual(len(self.device.commands),1)
        self.assertTrue(self.w.manual_save.isHidden())
    def test_manual_time_dst_gap_and_repeated_hour(self):
        from datetime import datetime,timezone
        def epoch(y,mo,d,h,m=0):return int(datetime(y,mo,d,h,m,tzinfo=timezone.utc).timestamp())
        state=dict(time_valid=True,epoch=epoch(2026,3,8,16),local_epoch=epoch(2026,3,8,9),offset=-480,dst=1,timezone_name='America/Los_Angeles')
        for name in ['America/Los_Angeles','']:
            state['timezone_name']=name
            with self.assertRaises(ValueError):native_app.manual_time_epoch(state,QtCore.QTime(2,30),0)
            self.assertEqual(native_app.manual_time_epoch(state,QtCore.QTime(1,30),0),epoch(2026,3,8,9,30))
        state.update(epoch=epoch(2026,11,1,18),local_epoch=epoch(2026,11,1,10),timezone_name='America/Los_Angeles')
        self.assertEqual(native_app.manual_time_epoch(state,QtCore.QTime(1,30),0),epoch(2026,11,1,9,30))
    def test_custom_zone_is_editable_and_all_zones_present(self):
        self.connect();self.assertGreater(self.w.zone.count(),500)
        for name in ['Asia/Kathmandu','Australia/Lord_Howe','Pacific/Chatham','Africa/Casablanca']:self.assertGreaterEqual(self.w.zone.findData(name),0)
        self.w.zone.setCurrentIndex(self.w.zone.count()-1);self.assertTrue(self.w.offset.isEnabled());self.assertTrue(self.w.dst.isEnabled())
        self.w.offset.setValue(345);self.click(self.w.zone_btn);self.assertEqual(self.device.commands[-1],dict(action='zone',offset=345,dst=1))
        self.w.zone.setCurrentIndex(self.w.zone.findData('Asia/Kathmandu'));self.click(self.w.zone_btn);self.assertEqual(self.device.commands[-1],dict(action='timezone',name='Asia/Kathmandu'))
    def test_disconnect_scan_label_and_upgrade_combined_action(self):
        self.connect();self.assertIn('Disconnect & search',self.w.scan_btn.text());self.assertIn('Disconnect to search',self.w.scan_hint.text())
        self.device.s.pop('wifi_scan_supported');self.w.render(self.device.s)
        with patch.object(QtWidgets.QMessageBox,'question',return_value=QtWidgets.QMessageBox.Yes):self.click(self.w.scan_btn)
        self.assertEqual(self.w.after_flash,('scan',None))
        self.device.s['wifi_scan_supported']=True;self.w.poll_job();self.wait();self.assertIsNone(self.w.after_flash);self.assertEqual(self.w.ssid.count(),2)

if __name__=='__main__':unittest.main()
