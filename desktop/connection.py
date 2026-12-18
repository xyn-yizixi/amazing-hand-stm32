import asyncio
import time
from bleak import BleakClient, BleakScanner
from dataclasses import dataclass
from enum import Enum

try:
    from bleak.backends.winrt.util import allow_sta
    allow_sta()
except ImportError:
    pass #Non windows

HAND_ANGLE_DATA = 0x00
HAND_INDEX_DATA=0x01
HAND_MIDDLE_DATA=0x02
HAND_RING_DATA=0x03
HAND_THUMB_DATA=0x04
HAND_CONNECTION = 0xAA
HAND_COMMAND_RESETMIDDLE = 0xF0
HAND_COMMAND_PERFORMANCE = 0xF1
HAND_COMMAND_OPENHAND = 0xF2
HAND_COMMAND_CLOSEHAND = 0xF3
HAND_COMMAND_OPENHANDPROGRESSIVE = 0xF4
HAND_COMMAND_SPREADHAND = 0xF5
HAND_COMMAND_CLENCHHAND = 0xF6
HAND_COMMAND_INDEXPOINTING = 0xF7
HAND_COMMAND_NONONO = 0xF8
HAND_COMMAND_PERFECT = 0xF9
HAND_COMMAND_VICTORY = 0xFA
HAND_COMMAND_PINCHED = 0xFB
HAND_COMMAND_SCISSORS = 0xFC
HAND_COMMAND_FUCK = 0xFD
HAND_RESPONSE_SUCCESS = 0xA1
HAND_RESPONSE_FINISH = 0xA2
HAND_RESPONSE_ERROR = 0xA0


class BleConnectionError(Exception):
    def __init__(self, message):
        super().__init__(message)
        self.message = message

    def __str__(self):
        return self.message


class HandResponseError(Exception):
    def __init__(self, message):
        super().__init__(message)
        self.message = message

    def __str__(self):
        return self.message



@dataclass
class Fingers:
    index0:int=0
    index1:int=0
    middle0:int=0
    middle1:int=0
    ring0:int=0
    ring1:int=0
    thumb0:int=0
    thumb1:int=0
    
@dataclass
class Finger:
    finger_id:int=0
    val0:int=0
    val1:int=0
BLE_WRITE_UUID = '0000fff2-0000-1000-8000-00805f9b34fb'
BLE_NOTIFY_UUID = '0000fff1-0000-1000-8000-00805f9b34fb'


async def scan_devices():
    scanner = BleakScanner()
    devices = await scanner.discover()
    return [{"display":d.name,"id":d.address} for d in devices]

class Hand(object):
    def __init__(self,device_address,timeout=0):
        self._client=BleakClient(
            device_address,
            timeout=timeout,
            disconnected_callback=self._disconnect_callback
            )
        self._is_connected=False
        self.disconnect_handler=None
        self.notify_handler=None
        self._rx_flag=asyncio.Event()
        self._rx_buffer=bytearray()
        self._device_properties={}
    def _disconnect_callback(self,client):
        self._is_connected=False
        if self.disconnect_handler:
            self.disconnect_handler(client)
    def _notify_callback(self, sender, data):
            self._feed_rx(bytes(data))
    def _feed_rx(self, data):
        self._rx_buffer.extend(data)
        self._rx_flag.set()
        if self.notify_handler:
            self.notify_handler(data)
    def _try_parse_pack(self):
            buf = self._rx_buffer
            idx = buf.find(b'\xff\xff\xff')
            if idx < 0:
                if len(buf) > 2:
                    del buf[:len(buf) - 2]
                return None
    
            if idx > 0:
                del buf[:idx]
    
            if len(buf) < 5:
                return None
    
            size = buf[4]
            if len(buf) < 5 + size:
                return None
    
            cmd = buf[3]
            data = bytes(buf[5:5 + size])
            del buf[:5 + size]
            return {"cmd": cmd, "data": data, "size": size}
    async def _read_pack(self,timeout=None):
        deadline = time.monotonic() + timeout if timeout else None
        while True:
            purse_data=self._try_parse_pack()
            if purse_data:
                return purse_data
            self._rx_flag.clear()
            remaining = None

            if deadline is not None:
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError("Read timeout.")
            try:
                await asyncio.wait_for(self._rx_flag.wait() ,timeout=remaining)
            except asyncio.TimeoutError:
                raise TimeoutError("Read timeout")
    async def _connect(self):
        await self._client.connect()
        self._is_connected = True
        self._device_properties['write'] = BLE_WRITE_UUID
        self._device_properties['notify'] = BLE_NOTIFY_UUID
    async def _write(self, data):
        if not self._is_connected:
            raise BleConnectionError("Device Closed")
        write_property = self._device_properties.get("write")
        if not write_property:
            raise BleConnectionError("BLE device has no property 'write'")
        return await self._client.write_gatt_char(write_property, data)
    async def _send_pack(self, cmd, data=b''):
        if cmd > 0xFF or cmd < 0x00:
            raise ValueError("command invalid")
        data = bytes(data)
        if len(data) > 255:
            raise ValueError("data too long (max 255 bytes)")

        self._rx_buffer.clear()
        self._rx_flag.clear()
        send_bytes = bytes([0xFF, 0xFF, 0xFF, cmd, len(data)]) + data
        return await self._write(bytearray(send_bytes))
    async def set_gesture(self,gesture:int):
        if gesture<0xF0 or gesture>0xFF:
            raise ValueError("Unknown gesture")
        return await self._send_pack(gesture)
    async def set_fingers(self,fingers:Fingers):
        if type(fingers)!=Fingers:
            raise ValueError("Must be Fingers type")
        ls=[fingers.index0,fingers.index1,
            fingers.middle0,fingers.middle1,
            fingers.ring0,fingers.ring1,
            fingers.thumb0,fingers.thumb1]
        for item in ls:
            if item>90 or item<-90:
                raise ValueError("Item value must be from -90 to 90")
        return await self._send_pack(HAND_ANGLE_DATA,bytes([it&0xFF for it in ls]))
    async def set_finger(self,finger:Finger):
        if type(finger)!=Finger:
            raise ValueError("Must be Finger type")
        ls=[finger.val0,finger.val1]
        if finger.finger_id<HAND_INDEX_DATA or finger.finger_id>HAND_THUMB_DATA:
            raise ValueError("Finger?")
        for item in ls:
            if item>90 or item<-90:
                raise ValueError("Item value must be from -90 to 90")
        return await self._send_pack(finger.finger_id,bytes([it&0xFF for it in ls]))
    async def set_gesture_until_finish(self,gesture):
        await self.set_gesture(gesture)
        if (await self._read_pack(timeout=10)).get('cmd')!=HAND_RESPONSE_SUCCESS:
            raise HandResponseError("Hand returned an error value")
        if (await self._read_pack(timeout=30)).get('cmd')!=HAND_RESPONSE_FINISH:
            raise HandResponseError("Hand returned an error value")
        return 1
    async def set_finger_until_finish(self,finger:Finger):
        await self.set_finger(finger)
        if (await self._read_pack(timeout=10)).get('cmd')!=HAND_RESPONSE_FINISH:
            raise HandResponseError("Hand returned an error value")
        return 1
    async def set_fingers_until_finish(self,finger:Fingers):
        await self.set_fingers(finger)
        if (await self._read_pack(timeout=10)).get('cmd')!=HAND_RESPONSE_FINISH:
            raise HandResponseError("Hand returned an error value")
        return 1
    async def _register_notify(self):
        if not self._is_connected:
            raise BleConnectionError("Device Closed")
        notify_property = self._device_properties.get("notify")
        if not notify_property:
            raise BleConnectionError("No property \'notify\'")
        return await self._client.start_notify(notify_property, self._notify_callback)
    
    async def connect(self,read_timeout=5):
        await self._connect()
        await self._register_notify()
        await self._send_pack(HAND_CONNECTION)
        if (await self._read_pack(read_timeout)).get('cmd')==HAND_RESPONSE_SUCCESS:
            return 1
        else:
            await self.disconnect()
            raise HandResponseError("Unrecognized hand")
        
    async def disconnect(self):
        await self._client.disconnect()
        self._is_connected=False
        return 1
    @property
    def is_connected(self):
        return self._is_connected
