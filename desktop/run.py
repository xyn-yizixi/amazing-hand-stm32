'''
coding:utf-8
By 伊茈茜
'''

import tkinter as tk
from tkinter import messagebox,ttk
import asyncio
import threading
import connection
import time
import hand_landmarker
import webbrowser
ACTIONS_CN = {
    "恢复中位": connection.HAND_COMMAND_RESETMIDDLE,
    "手势表演": connection.HAND_COMMAND_PERFORMANCE,
    "张开手": connection.HAND_COMMAND_OPENHAND,
    "握拳": connection.HAND_COMMAND_CLOSEHAND,
    "渐进张开手": connection.HAND_COMMAND_OPENHANDPROGRESSIVE,
    "展开手指": connection.HAND_COMMAND_SPREADHAND,
    "攥紧": connection.HAND_COMMAND_CLENCHHAND,
    "食指指向": connection.HAND_COMMAND_INDEXPOINTING,
    "摇指说不": connection.HAND_COMMAND_NONONO,
    "OK 手势": connection.HAND_COMMAND_PERFECT,
    "V 字手势": connection.HAND_COMMAND_VICTORY,
    "捏合": connection.HAND_COMMAND_PINCHED,
    "剪刀手": connection.HAND_COMMAND_SCISSORS,
    "Fuck You": connection.HAND_COMMAND_FUCK,
}
MODEL_PATH="./models/hand_landmarker.task"
class Main:
    def __init__(self):
        self.hand = None
        self._async_loop = None
        self._start_async_background_loop()
        self.draw_mainpage()
    def _start_async_background_loop(self):
        def run_loop():
            self._async_loop = asyncio.new_event_loop()
            asyncio.set_event_loop(self._async_loop)
            self._async_loop.run_forever()
        self._async_thread = threading.Thread(target=run_loop, daemon=True)
        self._async_thread.start()
        while self._async_loop is None or not self._async_loop.is_running():
            time.sleep(0.01)
    
    def _run_async(self, coro):
        future = asyncio.run_coroutine_threadsafe(coro, self._async_loop)
        return future.result() 
    def draw_mainpage(self):
        self.root=tk.Tk()
        self.root.title("机器手实验平台 - 254860323岳昭旭")
        self.root.geometry("800x600")
        self._connection_frame=ttk.Frame(self.root)
        self._connection_frame.place(x=10,y=10)
        self._select_device_list=ttk.Combobox(self._connection_frame, values="",width=30)
        self._select_device_list.pack(side=tk.LEFT)
        self._select_device_list['state']='readonly'
        self._select_device_button=tk.Button(self._connection_frame, text="扫描设备",command=self._threading_scan_devices)
        self._select_device_button.pack(side=tk.LEFT)
        self._connect_device_button=tk.Button(self._connection_frame, text="连接设备",command=self._threading_connect_device)
        self._connect_device_button.pack(side=tk.LEFT)
        self._open_landmarker_button=tk.Button(self.root, text="LandMarker手掌动作跟踪",command=self.run_landmarker,width=20,height=3)
        self._open_landmarker_button.place(x=130,y=80)
        self._open_gesture_psr_button=tk.Button(self.root, text="石头剪子布游戏",command=self.run_psr,width=20,height=3)
        self._open_gesture_psr_button.place(x=300,y=80)
        self.draw_gesture_buttons()
        self._open_aifadian() #正经项目就注释
        self.root.mainloop()
    def draw_gesture_buttons(self):
            self._page_state=1
            self._gesture_frame=ttk.Frame(self.root,width=100,height=600)
            self._gesture_frame.pack_propagate(0)
            self._gesture_frame.place(x=10,y=50)
            self._gesture_area_label=tk.Label(self._gesture_frame,text="选择手势")
            self._gesture_area_label.place(x=0,y=0)
            self._gesture_buttons=[]
            id=0
            for disp,gestid in ACTIONS_CN.items():
                button=tk.Button(self._gesture_frame,
                text=disp,
                width=13,
                command=lambda g=gestid: self._threading_execute_gesture(g)
                )
                self._gesture_buttons.append(button)
                button.place(x=0,y=id*30+30)
                id+=1
    @staticmethod
    def _open_aifadian():
        ayn=messagebox.askyesno("喵~","主人可以赞助姐姐嘛，咱快买不起🍥了喵~\n感谢支持喵~")
        if ayn:
            webbrowser.open("https://ifdian.net/a/yizixi")
    def _execute_gesture(self,val):
        if self.hand and self.hand.is_connected:
            for it in self._gesture_buttons:
                it['state']='disabled'
            try:
                self._run_async(self.hand.set_gesture_until_finish(val))
            except Exception as raised_exception:
                messagebox.showerror("Error",str(raised_exception))
            finally:
                for it in self._gesture_buttons:
                    it['state']='normal'
        else:
            messagebox.showwarning("Warning","Disconnected")
    def _threading_scan_devices(self):
        threading.Thread(target=self._scan_devices).start()
    def _threading_execute_gesture(self,val):
        threading.Thread(target=lambda:self._execute_gesture(val)).start()
    def run_landmarker(self):
        hand=self.hand
        if self.hand==None or not (self.hand.is_connected):
            messagebox.showinfo("提示","机械手未连接,启动demo模式")
            hand=None
        
        landmarker=hand_landmarker.LandMarker(hand=hand,
                                   async_loop=self._async_loop,
                                   model_path=MODEL_PATH
                                   )
        landmarker.run()
    def run_psr(self):
        messagebox.showinfo("喵~","功能还未开发好,主人以后再来喵~")
    def _scan_devices(self):
        self._select_device_list['state']='disabled'
        self._select_device_button["state"]='disabled'
        self._connect_device_button["state"]='disabled'
        self._select_device_button['text']="扫描中"
        display_title=[]
        try:
            self.device_list=self._run_async(connection.scan_devices())
            for dt in self.device_list:
                display_title.append("{}({})".format(dt.get("display"),dt.get("id")))
        except Exception as raised_exception:
            messagebox.showerror("Error",str(raised_exception))
        self._select_device_list['values']=display_title
        self._select_device_button["state"]='normal'
        self._connect_device_button["state"]='normal'
        self._select_device_button['text']="扫描设备"
        self._select_device_list['state']='readonly'
    def _threading_connect_device(self):
        threading.Thread(target=self._connect_devices).start()
    def _connect_devices(self):
        if self._connect_device_button['text']=="连接设备":
            val=self._select_device_list.current()
            if val==-1:
                messagebox.showwarning("提示","请选择设备")
                return
            self.hand=connection.Hand(device_address=self.device_list[val].get("id"),timeout=10)
            self._select_device_list['state']='disabled'
            self._select_device_button["state"]='disabled'
            self._connect_device_button["state"]='disabled'
            self._connect_device_button['text']="正在连接"
            try:
                connection_status=self._run_async(self.hand.connect())
            except Exception as raised_exception:
                messagebox.showerror("Error",str(raised_exception))
                self._select_device_list['state']='readonly'
                self._select_device_button["state"]='normal'
                self._connect_device_button["state"]='normal'
                self._connect_device_button['text']="连接设备"
                return
                
            self._select_device_list['state']='disabled'
            self._select_device_button["state"]='disabled'
            self._connect_device_button["state"]='normal'
            self._connect_device_button['text']="断开连接"
        else:
            try:
                asyncio.run(self.hand.disconnect())
            except Exception as raised_exception:
                messagebox.showerror("Error",str(raised_exception))
            else:
                self._select_device_list['state']='readonly'
                self._select_device_button["state"]='normal'
                self._connect_device_button["state"]='normal'
                self._connect_device_button['text']="连接设备"
    

if __name__=="__main__":
    Main()

