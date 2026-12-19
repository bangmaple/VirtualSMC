//
//  KeyImplementations.cpp
//  SMCBatteryManager
//
//  Copyright © 2018 usrsse2. All rights reserved.
//

#include "KeyImplementations.hpp"
#include "SMCBatteryManager.hpp"
#include <i386/proc_reg.h>
#include <kern/clock.h>

SMC_RESULT ACID::readAccess() {
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	auto extConnected = BatteryManager::getShared()->externalPowerConnected();
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	if (extConnected) {
		// Have some dummy value here for now, because ACPI has no means of getting adapter info
		// like power, voltage, serial number through only 2 pins - Vcc and GND.
		data[0] = 0xba;
		data[1] = 0xbe;
		data[2] = 0x3c;
		data[3] = 0x45;
		data[4] = 0xc0;
		data[5] = 0x03;
		data[6] = 0x10;
		data[7] = 0x43;
		// HP fork: with a known rating (ACPI ACWT), use the descriptor layout AppleSmartBatteryManager decodes
		// into AdapterDetails Watts/Current/AdapterVoltage (little-endian u64):
		//   [7:0] family, [32:8] serial, [35:33] voltage code (0=20 V, 4=15 V), [43:36] watts (legacy),
		//   [46:44] source (non-zero selects this layout), [55:48] current / 25 mA.
		// Voltage is the same ESTIMATE as VD0R; current = rating / voltage.
		auto bm = BatteryManager::getShared();
		uint32_t watts = 0;
		IOSimpleLockLock(bm->stateLock);
		for (uint32_t i = 0; i < bm->adapterCount && i < BatteryManagerState::MaxAcAdaptersSupported; i++)
			if (bm->state.acInfo[i].connected && bm->state.acInfo[i].watts > watts)
				watts = bm->state.acInfo[i].watts;
		IOSimpleLockUnlock(bm->stateLock);
		if (watts >= 27) {
			uint64_t vcode = watts >= 45 ? 0 : 4;               // 20 V : 15 V
			uint64_t mv = watts >= 45 ? 20000 : 15000;
			uint64_t ma = watts * 1000000ULL / mv;
			uint64_t cur = ma / 25;
			if (cur > 0xFF) cur = 0xFF;
			uint64_t v = 0xbaULL | (0x453cbeULL << 8) | (vcode << 33) | ((static_cast<uint64_t>(watts) & 0xFF) << 36) |
				(1ULL << 44) | (cur << 48);
			for (int i = 0; i < 8; i++)
				data[i] = static_cast<uint8_t>(v >> (8 * i));
		} else if (watts) {
			// legacy layout (no current/voltage): only replace the watts field [43:36]
			uint64_t v = 0x431003c0453cbebaULL;
			v = (v & ~(0xFFULL << 36)) | ((static_cast<uint64_t>(watts) & 0xFF) << 36);
			for (int i = 0; i < 8; i++)
				data[i] = static_cast<uint8_t>(v >> (8 * i));
		}
	} else {
		memset(data, 0, size);
	}
	return SmcSuccess;
}

SMC_RESULT ACIN::readAccess() {
	bool *ptr = reinterpret_cast<bool *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = BatteryManager::getShared()->externalPowerConnected();
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT AC_N::readAccess() {
	data[0] = BatteryManager::getShared()->adapterCount;
	return SmcSuccess;
}

SMC_RESULT B0AC::readAccess() {
	int16_t *ptr = reinterpret_cast<int16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[index].state.signedPresentRate);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT B0AV::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[index].state.presentVoltage);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT B0BI::readAccess() {
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	data[0] = BatteryManager::getShared()->state.btInfo[index].connected;
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT B0CT::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[index].cycle);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}


SMC_RESULT B0FC::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[index].state.lastFullChargeCapacity);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT B0PS::readAccess() {
	//TODO: find what is its value when battery is the active power source
	data[0] = data[1] = 0;
	return SmcSuccess;
}

SMC_RESULT B0RM::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[index].state.remainingCapacity);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT B0St::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->calculateBatteryStatus(index));
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT B0TF::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	auto state = BatteryManager::getShared()->state.btInfo[index].state.state & ACPIBattery::BSTStateMask;
	if (state == ACPIBattery::BSTCharging)
		*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[index].state.timeToFull);
	else
		*ptr = 0xffff;
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT BATP::readAccess() {
	bool *ptr = reinterpret_cast<bool *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = BatteryManager::getShared()->externalPowerConnected() == false;
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT BBAD::readAccess() {
	// TODO: what's with multiple batteries?
	bool *ptr = reinterpret_cast<bool *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = BatteryManager::getShared()->state.btInfo[0].state.bad;
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT BBIN::readAccess() {
	bool *ptr = reinterpret_cast<bool *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = BatteryManager::getShared()->batteriesConnected();
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT BFCL::readAccess() {
	//TODO: implement this
	data[0] = 100;
	return SmcSuccess;
}

SMC_RESULT BNum::readAccess() {
	data[0] = BatteryManager::getShared()->batteriesCount;
	return SmcSuccess;
}

SMC_RESULT BSIn::readAccess() {
	enum {
		BSInCharging          = 1,
		BSInACPresent         = 2,
		BSInACPresenceChanged = 4,
		BSInOSStopCharge      = 8,
		BSInOSCalibrationReq  = 16,
		BSInBTQueryInProgress = 32,
		BSInBTOk              = 64,
		BSInAdcInProgress     = 128
	};

	data[0] = BSInBTOk;
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	if (BatteryManager::getShared()->externalPowerConnected()) {
		if (!BatteryManager::getShared()->batteriesAreFull())
			data[0] |= BSInCharging;
		data[0] |= BSInACPresent;
	}
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT BRSC::readAccess() {
	// TODO: what's with multiple batteries?
	data[0] = 0;
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	if (!BatteryManager::getShared()->batteriesCount ||
		!BatteryManager::getShared()->state.btInfo[0].connected)
		data[1] = 0;
	else if (BatteryManager::getShared()->state.btInfo[0].state.chargeLevel)
		data[1] = BatteryManager::getShared()->state.btInfo[0].state.chargeLevel;
	else if (BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity > 0 &&
		BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity != BatteryInfo::ValueUnknown &&
		BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity <= BatteryInfo::ValueMax)
		data[1] = BatteryManager::getShared()->state.btInfo[0].state.remainingCapacity * 100 / BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity;
	else
		data[1] = 0;
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT CHBI::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[0].state.chargingCurrent);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT CHBV::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = OSSwapHostToBigInt16(BatteryManager::getShared()->state.btInfo[0].state.chargingVoltage);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT CHLC::readAccess() {
	// TODO: does it have any other values?
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	if (BatteryManager::getShared()->batteriesCount > 0 &&
		BatteryManager::getShared()->state.btInfo[0].connected &&
		BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity > 0 &&
		BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity != BatteryInfo::ValueUnknown &&
		BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity <= BatteryInfo::ValueMax &&
		BatteryManager::getShared()->state.btInfo[0].state.remainingCapacity > 0 &&
		BatteryManager::getShared()->state.btInfo[0].state.remainingCapacity != BatteryInfo::ValueUnknown &&
		BatteryManager::getShared()->state.btInfo[0].state.remainingCapacity <= BatteryInfo::ValueMax &&
		BatteryManager::getShared()->state.btInfo[0].state.remainingCapacity >= BatteryManager::getShared()->state.btInfo[0].state.lastFullChargeCapacity)
		data[0] = 2;
	else
		data[0] = 1;
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

SMC_RESULT TB0T::readAccess() {
	uint16_t *ptr = reinterpret_cast<uint16_t *>(data);
	IOSimpleLockLock(BatteryManager::getShared()->stateLock);
	*ptr = VirtualSMCAPI::encodeSp(SmcKeyTypeSp78, BatteryManager::getShared()->state.btInfo[index].state.temperature);
	IOSimpleLockUnlock(BatteryManager::getShared()->stateLock);
	return SmcSuccess;
}

// ---------------------------------------------------------------------------------------------
// HP fork (battery-health-20261215)
// ---------------------------------------------------------------------------------------------

SMC_RESULT BDVT::readAccess() {
	return SmcSuccess;
}

SMC_RESULT BDVT::writeAccess() {
	// powerd/AppleSmartBatteryManager may toggle this when "Manage battery longevity" changes.
	// The value is only stored: charging itself is controlled by the HP EC/BIOS, not by this key.
	return SmcSuccess;
}

namespace {
	constexpr uint32_t MsrRaplPowerUnit = 0x606;
	constexpr uint32_t MsrPlatformEnergyCounter = 0x64D;
	constexpr uint64_t PsysMinIntervalNs = 500000000ULL;
	constexpr uint64_t PsysMaxIntervalUs = 60000000ULL;
	constexpr uint64_t PsysMinMilliwatts = 300;
	constexpr uint64_t PsysMaxMilliwatts = 200000;

	IOSimpleLock *psysLock {nullptr};
	bool psysEnabled {false};
	bool psysValid {false};
	uint32_t psysEsu {0};
	uint32_t psysLastCount {0};
	uint64_t psysLastNs {0};
	uint32_t psysMilliwatts {0};

	uint64_t nowNs() {
		uint64_t ns = 0;
		absolutetime_to_nanoseconds(mach_absolute_time(), &ns);
		return ns;
	}

	// Platform power from the RAPL Psys energy counter, milliwatts. False if unavailable.
	bool psysSample(uint32_t &mw) {
		if (!psysEnabled || !psysLock)
			return false;
		IOSimpleLockLock(psysLock);
		uint64_t now = nowNs();
		if (now - psysLastNs >= PsysMinIntervalNs) {
			uint32_t lo = 0, hi = 0;
			if (rdmsr_carefully(MsrPlatformEnergyCounter, &lo, &hi) != 0) {
				psysEnabled = psysValid = false;
			} else {
				uint64_t dtUs = (now - psysLastNs) / 1000;
				uint32_t delta = lo - psysLastCount;
				if (dtUs > 0 && dtUs <= PsysMaxIntervalUs) {
					uint64_t uJ = (static_cast<uint64_t>(delta) * 1000000ULL) >> psysEsu;
					uint64_t m = uJ * 1000ULL / dtUs;
					psysValid = m >= PsysMinMilliwatts && m <= PsysMaxMilliwatts;
					if (psysValid)
						psysMilliwatts = static_cast<uint32_t>(m);
				}
				psysLastCount = lo;
				psysLastNs = now;
			}
		}
		bool ok = psysEnabled && psysValid;
		mw = psysMilliwatts;
		IOSimpleLockUnlock(psysLock);
		return ok;
	}

	// Battery power in mW: > 0 discharging, < 0 charging, 0 idle/full.
	int32_t batteryMilliwatts(bool &external) {
		auto bm = BatteryManager::getShared();
		int64_t total = 0;
		IOSimpleLockLock(bm->stateLock);
		external = bm->externalPowerConnected();
		for (uint32_t i = 0; i < bm->batteriesCount && i < BatteryManagerState::MaxBatteriesSupported; i++) {
			auto &bi = bm->state.btInfo[i];
			if (!bi.connected)
				continue;
			int64_t mw = static_cast<int64_t>(bi.state.signedPresentRate < 0 ? -bi.state.signedPresentRate : bi.state.signedPresentRate) *
				static_cast<int64_t>(bi.state.presentVoltage) / 1000;
			auto st = bi.state.state & ACPIBattery::BSTStateMask;
			if (st == ACPIBattery::BSTDischarging)
				total += mw;
			else if (st == ACPIBattery::BSTCharging)
				total -= mw;
		}
		IOSimpleLockUnlock(bm->stateLock);
		if (total > INT32_MAX) total = INT32_MAX;
		if (total < INT32_MIN) total = INT32_MIN;
		return static_cast<int32_t>(total);
	}

	// Adapter rating in watts from ACPI ACWT (0 = unknown).
	uint32_t adapterWatts() {
		auto bm = BatteryManager::getShared();
		uint32_t w = 0;
		IOSimpleLockLock(bm->stateLock);
		for (uint32_t i = 0; i < bm->adapterCount && i < BatteryManagerState::MaxAcAdaptersSupported; i++)
			if (bm->state.acInfo[i].connected && bm->state.acInfo[i].watts > w)
				w = bm->state.acInfo[i].watts;
		IOSimpleLockUnlock(bm->stateLock);
		return w;
	}

	// ESTIMATED USB-PD contract voltage (mV) from the adapter rating: the PD voltage is not exposed by
	// ACPI on this machine. >= 45 W -> 20 V, >= 27 W -> 15 V, else 9 V; 20 V if the rating is unknown.
	uint32_t adapterMillivoltsEstimate(uint32_t watts) {
		if (watts == 0 || watts >= 45) return 20000;
		if (watts >= 27) return 15000;
		return 9000;
	}

	// Adapter input power in mW on AC (0 on battery / unknown).
	int64_t adapterMilliwatts() {
		bool external = false;
		int32_t batt = batteryMilliwatts(external);
		if (!external)
			return 0;
		uint32_t psys = 0;
		if (!psysSample(psys))
			return 0;
		// batt > 0: the battery is discharging while on AC (hybrid boost / adapter overload), so the
		// adapter delivers system power minus the battery share. batt < 0: the adapter also charges.
		int64_t mw = static_cast<int64_t>(psys) - static_cast<int64_t>(batt);
		if (mw < 0)
			mw = 0;
		uint32_t rating = adapterWatts();
		// The adapter cannot deliver more than its rating; above it the battery covers the rest.
		if (rating && mw > static_cast<int64_t>(rating) * 1000)
			mw = static_cast<int64_t>(rating) * 1000;
		return mw;
	}

	SMC_RESULT storeWatts(SMC_DATA *data, int64_t milliwatts) {
		uint32_t e = VirtualSMCAPI::encodeFlt(static_cast<float>(milliwatts) / 1000.0f);
		lilu_os_memcpy(data, &e, sizeof(e));
		return SmcSuccess;
	}
}

void powerKeysInit(bool psysAllowed) {
	psysLock = IOSimpleLockAlloc();
	if (!psysLock || !psysAllowed)
		return;
	uint32_t lo = 0, hi = 0;
	if (rdmsr_carefully(MsrRaplPowerUnit, &lo, &hi) != 0) {
		SYSLOG("sbat", "RAPL power unit MSR unavailable, no Psys");
		return;
	}
	psysEsu = (lo >> 8) & 0x1F;
	if (rdmsr_carefully(MsrPlatformEnergyCounter, &lo, &hi) != 0) {
		SYSLOG("sbat", "Psys energy counter MSR unavailable");
		return;
	}
	psysLastCount = lo;
	psysLastNs = nowNs();
	psysEnabled = true;
	SYSLOG("sbat", "Psys energy counter enabled (esu %u, count %u)", psysEsu, lo);
}

SMC_RESULT PPBR::readAccess() {
	bool external = false;
	return storeWatts(data, batteryMilliwatts(external));
}

SMC_RESULT PSTR::readAccess() {
	bool external = false;
	int32_t batt = batteryMilliwatts(external);
	uint32_t psys = 0;
	if (psysSample(psys))
		return storeWatts(data, psys);
	// No Psys: on battery the system runs from the battery; on AC the system draw is unknown.
	return storeWatts(data, (!external && batt > 0) ? batt : 0);
}

SMC_RESULT PDTR::readAccess() {
	return storeWatts(data, adapterMilliwatts());
}

SMC_RESULT VD0R::readAccess() {
	// DC-in voltage (V). ESTIMATED from the adapter rating (see adapterMillivoltsEstimate).
	bool external = false;
	batteryMilliwatts(external);
	uint32_t mv = external ? adapterMillivoltsEstimate(adapterWatts()) : 0;
	uint32_t e = VirtualSMCAPI::encodeFlt(static_cast<float>(mv) / 1000.0f);
	lilu_os_memcpy(data, &e, sizeof(e));
	return SmcSuccess;
}

SMC_RESULT ID0R::readAccess() {
	// DC-in current (A) = PDTR / VD0R.
	int64_t mw = adapterMilliwatts();
	float amps = 0.0f;
	if (mw > 0)
		amps = static_cast<float>(mw) / static_cast<float>(adapterMillivoltsEstimate(adapterWatts()));
	uint32_t e = VirtualSMCAPI::encodeFlt(amps);
	lilu_os_memcpy(data, &e, sizeof(e));
	return SmcSuccess;
}

SMC_RESULT BCLM::update(const SMC_DATA *src) {
	uint8_t v = src[0];
	if (v > 100)
		return SmcBadArgumentError;
	auto res = VirtualSMCValue::update(src);
	atomic_store_explicit(&BatteryManager::getShared()->chargeLimit, v, memory_order_release);
	BatteryManager::getShared()->chargeControlRequest();
	return res;
}

SMC_RESULT CH0B::update(const SMC_DATA *src) {
	auto res = VirtualSMCValue::update(src);
	atomic_store_explicit(&BatteryManager::getShared()->chargeInhibitB, src[0], memory_order_release);
	BatteryManager::getShared()->chargeControlRequest();
	return res;
}

SMC_RESULT CH0C::update(const SMC_DATA *src) {
	auto res = VirtualSMCValue::update(src);
	atomic_store_explicit(&BatteryManager::getShared()->chargeInhibitC, src[0], memory_order_release);
	BatteryManager::getShared()->chargeControlRequest();
	return res;
}
