use surfxr_common::anyhow::{Result, bail, ensure};
use cpal::{Device, platform::DeviceInner};
use rodio::DeviceTrait;
use windows::{
    Win32::{
        Devices::FunctionDiscovery::PKEY_Device_FriendlyName,
        Media::Audio::{
            DEVICE_STATE_ACTIVE, Endpoints::IAudioEndpointVolume, IMMDevice, IMMDeviceEnumerator,
            MMDeviceEnumerator, eCapture, eRender,
        },
        System::Com::{self, CLSCTX_ALL, COINIT_MULTITHREADED, STGM_READ},
    },
    core::GUID,
};

fn get_windows_device(device: &Device) -> Result<IMMDevice> {
    let device_name = device.name()?;

    unsafe {
        // One COM apartment reference per thread, including periodic endpoint checks.
        struct Apartment(bool);
        impl Drop for Apartment {
            fn drop(&mut self) {
                if self.0 { unsafe { Com::CoUninitialize(); } }
            }
        }
        thread_local! {
            static APARTMENT: Apartment = Apartment(unsafe {
                Com::CoInitializeEx(None, COINIT_MULTITHREADED).is_ok()
            });
        }
        APARTMENT.with(|_| ());

        let imm_device_enumerator: IMMDeviceEnumerator =
            Com::CoCreateInstance(&MMDeviceEnumerator, None, CLSCTX_ALL)?;

        let direction = if device.supports_output() {
            eRender
        } else {
            eCapture
        };
        let imm_device_collection =
            imm_device_enumerator.EnumAudioEndpoints(direction, DEVICE_STATE_ACTIVE)?;

        for i in 0..imm_device_collection.GetCount()? {
            let imm_device = imm_device_collection.Item(i)?;

            let imm_device_name = imm_device
                .OpenPropertyStore(STGM_READ)?
                .GetValue(&PKEY_Device_FriendlyName)?
                .to_string();

            if imm_device_name == device_name {
                return Ok(imm_device);
            }
        }

        bail!("No device found with specified name")
    }
}

pub fn get_windows_device_id(device: &Device) -> Result<String> {
    unsafe {
        let imm_device = get_windows_device(device)?;

        let id_str_ptr = imm_device.GetId()?;
        let id_str = id_str_ptr.to_string()?;
        Com::CoTaskMemFree(Some(id_str_ptr.0 as _));

        Ok(id_str)
    }
}

// Steam's capture endpoint maps scalar 1.0 to +30 dB, not unity. Keep local
// microphone gain meaningful and preserve attenuation/mute chosen by the user.
#[must_use]
pub struct EndpointRestore {
    endpoint: IAudioEndpointVolume,
    gain: Option<(f32, f32)>,
}
fn unchanged_gain(current: f32, applied: f32) -> bool {
    (current - applied).abs() < 0.001
}
#[test]
fn preserve_manual_gain_adjustment() {
    assert!(unchanged_gain(0.0, 0.0));
    assert!(!unchanged_gain(-3.0, 0.0));
    assert!(!unchanged_gain(f32::NAN, 0.0));
}
impl Drop for EndpointRestore {
    fn drop(&mut self) {
        unsafe {
            // Never override a user's newer choice on the same endpoint.
            if let Some((before, applied)) = self.gain {
                if self.endpoint.GetMasterVolumeLevel().is_ok_and(|db| unchanged_gain(db, applied)) {
                    self.endpoint.SetMasterVolumeLevel(before, &GUID::zeroed()).ok();
                }
            } else if self.endpoint.GetMute().is_ok_and(|v| v.as_bool()) {
                self.endpoint.SetMute(false, &GUID::zeroed()).ok();
            }
        }
    }
}

pub fn cap_steam_microphone_boost_windows(device: &Device) -> Result<Option<EndpointRestore>> {
    if !device.name()?.to_lowercase().contains("steam streaming microphone") {
        return Ok(None);
    }
    unsafe {
        let endpoint = get_windows_device(device)?;
        let volume = endpoint.Activate::<IAudioEndpointVolume>(CLSCTX_ALL, None)?;
        let previous_db = volume.GetMasterVolumeLevel()?;
        ensure!(previous_db.is_finite(), "Invalid virtual microphone gain");
        if previous_db <= 0.0 {
            return Ok(None);
        }
        let (mut minimum, mut maximum, mut step) = (0.0, 0.0, 0.0);
        volume.GetVolumeRange(&mut minimum, &mut maximum, &mut step)?;
        ensure!(minimum <= 0.0 && maximum >= 0.0, "Virtual microphone lacks unity gain");
        volume.SetMasterVolumeLevel(0.0, &GUID::zeroed())?;
        let mut guard = EndpointRestore { endpoint:volume, gain:Some((previous_db,0.0)) };
        let applied = guard.endpoint.GetMasterVolumeLevel()?;
        guard.gain = Some((previous_db,applied));
        ensure!(applied <= 0.001, "Virtual microphone boost remains enabled");
        Ok(Some(guard))
    }
}

// device must be an output device
pub fn mute_for_stream(device: &Device) -> Result<Option<EndpointRestore>> {
    unsafe {
        let imm_device = get_windows_device(device)?;

        let endpoint_volume = imm_device.Activate::<IAudioEndpointVolume>(CLSCTX_ALL, None)?;

        if endpoint_volume.GetMute()?.as_bool() { return Ok(None); }
        endpoint_volume.SetMute(true, &GUID::zeroed())?;
        Ok(Some(EndpointRestore { endpoint:endpoint_volume, gain:None }))
    }
}

pub fn is_same_device(device1: &Device, device2: &Device) -> bool {
    let DeviceInner::Wasapi(dev1) = device1.as_inner();
    let DeviceInner::Wasapi(dev2) = device2.as_inner();

    dev1 == dev2
}
