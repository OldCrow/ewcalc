// ewcalc_bridge.cpp
// C bridge implementation. Each presenter is wrapped in a struct that owns
// the C++ presenter object plus the registered C callback + context pointer.

#include "ewcalc_bridge.h"

#include <cassert>
#include <ewpresenter/propagation_presenter.h>
#include <ewpresenter/link_presenter.h>
#include <ewpresenter/receiver_presenter.h>
#include <ewpresenter/jamming_presenter.h>
#include <ewpresenter/location_presenter.h>
#include <ewpresenter/radar_presenter.h>
#include <ewpresenter/detection_presenter.h>
#include <ewpresenter/doppler_presenter.h>
#include <ewpresenter/radar_jamming_presenter.h>
#include <ewpresenter/digital_presenter.h>
#include <ewpresenter/antenna_presenter.h>
#include <ewpresenter/reference_data.h>

#include <algorithm>
#include <cstring>
#include <vector>

static_assert(EWP_RECEIVER_MAX_STAGES == ewpresenter::ReceiverPresenter::kMaxStages,
              "bridge and presenter disagree on the stage cap");

namespace {

// Copy a std::string into a fixed-size C char array, always null-terminating.
// Debug: asserts no truncation occurs. Release: writes a visible sentinel so
// truncation is always detectable in production UI output (test_formatter
// is the primary guard — all formatter outputs must be < N bytes).
template<std::size_t N>
void copy_str(char (&dst)[N], const std::string& src) noexcept {
    assert(src.size() < N && "Formatter output exceeds bridge buffer — increase EWP_STR_MAX");
    if (src.size() < N) {
        std::memcpy(dst, src.data(), src.size());
        dst[src.size()] = '\0';
    } else {
        static constexpr char kTrunc[] = "~TRUNC~";
        static_assert(sizeof(kTrunc) <= N, "EWP_STR_MAX is too small for truncation sentinel");
        std::memcpy(dst, kTrunc, sizeof(kTrunc));  // includes null terminator
    }
}

// ── Propagation ──────────────────────────────────────────────────────────────

struct PropagationWrapper {
    ewpresenter::PropagationPresenter presenter;
    EwpPropagationCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpPropagationOutput to_c(const ewpresenter::PropagationPresenter::Output& o) noexcept {
    EwpPropagationOutput out{};
    copy_str(out.fspl_str,          o.fspl_str);
    copy_str(out.two_ray_loss_str,  o.two_ray_loss_str);
    copy_str(out.fresnel_zone_str,  o.fresnel_zone_str);
    copy_str(out.path_loss_str,     o.path_loss_str);
    copy_str(out.regime_str,        o.regime_str);
    copy_str(out.earth_bulge_str,      o.earth_bulge_str);
    copy_str(out.horizon_range_str,    o.horizon_range_str);
    copy_str(out.diffraction_loss_str, o.diffraction_loss_str);
    out.valid = o.valid;
    return out;
}

// ── Link ─────────────────────────────────────────────────────────────────────

struct LinkWrapper {
    ewpresenter::LinkPresenter presenter;
    EwpLinkCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpLinkOutput to_c(const ewpresenter::LinkPresenter::Output& o) noexcept {
    EwpLinkOutput out{};
    copy_str(out.received_power_str,  o.received_power_str);
    copy_str(out.path_loss_str,       o.path_loss_str);
    copy_str(out.fresnel_zone_str,    o.fresnel_zone_str);
    copy_str(out.regime_str,          o.regime_str);
    copy_str(out.link_margin_str,     o.link_margin_str);
    copy_str(out.effective_range_str, o.effective_range_str);
    copy_str(out.range_regime_str,    o.range_regime_str);
    out.valid = o.valid;
    return out;
}

// ── Receiver ─────────────────────────────────────────────────────────────────

struct ReceiverWrapper {
    ewpresenter::ReceiverPresenter presenter;
    EwpReceiverCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpReceiverOutput to_c(const ewpresenter::ReceiverPresenter::Output& o) noexcept {
    EwpReceiverOutput out{};
    copy_str(out.sensitivity_str,        o.sensitivity_str);
    copy_str(out.cascaded_nf_str,        o.cascaded_nf_str);
    copy_str(out.sfdr2_str,              o.sfdr2_str);
    copy_str(out.sfdr3_str,              o.sfdr3_str);
    copy_str(out.digital_dr_str,         o.digital_dr_str);
    copy_str(out.digital_sqnr_str,       o.digital_sqnr_str);
    copy_str(out.system_noise_temp_str,  o.system_noise_temp_str);
    copy_str(out.system_nf_str,          o.system_nf_str);
    out.valid = o.valid;
    return out;
}

// ── Jamming ──────────────────────────────────────────────────────────────────

struct JammingWrapper {
    ewpresenter::JammingPresenter presenter;
    EwpJammingCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpJammingOutput to_c(const ewpresenter::JammingPresenter::Output& o) noexcept {
    EwpJammingOutput out{};
    copy_str(out.js_ratio_str,          o.js_ratio_str);
    copy_str(out.signal_at_rx_str,      o.signal_at_rx_str);
    copy_str(out.jammer_at_rx_str,      o.jammer_at_rx_str);
    copy_str(out.optimum_bw_str,        o.optimum_bw_str);
    copy_str(out.duty_cycle_str,        o.duty_cycle_str);
    copy_str(out.burnthrough_range_str, o.burnthrough_range_str);
    out.valid = o.valid;
    return out;
}

// ── Location ─────────────────────────────────────────────────────────────────

struct LocationWrapper {
    ewpresenter::LocationPresenter presenter;
    EwpLocationCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpLocationOutput to_c(const ewpresenter::LocationPresenter::Output& o) noexcept {
    EwpLocationOutput out{};
    copy_str(out.cep_aoa_str,  o.cep_aoa_str);
    copy_str(out.cep_tdoa_str, o.cep_tdoa_str);
    copy_str(out.cep_eep_str,  o.cep_eep_str);
    out.valid = o.valid;
    return out;
}

// ── Radar ────────────────────────────────────────────────────────────────────

struct RadarWrapper {
    ewpresenter::RadarPresenter presenter;
    EwpRadarCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpRadarOutput to_c(const ewpresenter::RadarPresenter::Output& o) noexcept {
    EwpRadarOutput out{};
    copy_str(out.max_range_str,       o.max_range_str);
    copy_str(out.two_way_loss_str,    o.two_way_loss_str);
    copy_str(out.pulse_compression_gain_str,    o.pulse_compression_gain_str);
    copy_str(out.coherent_integration_gain_str, o.coherent_integration_gain_str);
    copy_str(out.lpi_advantage_str,   o.lpi_advantage_str);
    copy_str(out.target_rcs_str,      o.target_rcs_str);
    out.valid = o.valid;
    return out;
}

// ── Detection ────────────────────────────────────────────────────────────────

struct DetectionWrapper {
    ewpresenter::DetectionPresenter presenter;
    EwpDetectionCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpDetectionOutput to_c(const ewpresenter::DetectionPresenter::Output& o) noexcept {
    EwpDetectionOutput out{};
    copy_str(out.required_snr_str,            o.required_snr_str);
    copy_str(out.required_snr_albersheim_str, o.required_snr_albersheim_str);
    copy_str(out.fluctuation_loss_str,        o.fluctuation_loss_str);
    copy_str(out.dwell_time_str,              o.dwell_time_str);
    copy_str(out.hits_per_scan_str,           o.hits_per_scan_str);
    copy_str(out.far_str,                     o.far_str);
    out.valid = o.valid;
    return out;
}

// ── Radar Jamming ────────────────────────────────────────────────────────────

struct RadarJammingWrapper {
    ewpresenter::RadarJammingPresenter presenter;
    EwpRadarJammingCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpRadarJammingOutput to_c(const ewpresenter::RadarJammingPresenter::Output& o) noexcept {
    EwpRadarJammingOutput out{};
    copy_str(out.js_ratio_str,          o.js_ratio_str);
    copy_str(out.js_margin_str,         o.js_margin_str);
    copy_str(out.burnthrough_range_str, o.burnthrough_range_str);
    copy_str(out.status_str,            o.status_str);
    out.jammer_effective = o.jammer_effective;
    out.valid = o.valid;
    return out;
}

// ── Doppler & Resolution ─────────────────────────────────────────────────────

struct DopplerWrapper {
    ewpresenter::DopplerPresenter presenter;
    EwpDopplerCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpDopplerOutput to_c(const ewpresenter::DopplerPresenter::Output& o) noexcept {
    EwpDopplerOutput out{};
    copy_str(out.doppler_shift_str,        o.doppler_shift_str);
    copy_str(out.unambiguous_range_str,    o.unambiguous_range_str);
    copy_str(out.blind_speed_str,          o.blind_speed_str);
    copy_str(out.unambiguous_velocity_str, o.unambiguous_velocity_str);
    copy_str(out.range_resolution_str,     o.range_resolution_str);
    copy_str(out.cross_range_az_str,       o.cross_range_az_str);
    copy_str(out.cross_range_el_str,       o.cross_range_el_str);
    out.valid = o.valid;
    return out;
}

// ── Digital ──────────────────────────────────────────────────────────────────

struct DigitalWrapper {
    ewpresenter::DigitalPresenter presenter;
    EwpDigitalCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpDigitalOutput to_c(const ewpresenter::DigitalPresenter::Output& o) noexcept {
    EwpDigitalOutput out{};
    copy_str(out.eb_no_str,                    o.eb_no_str);
    copy_str(out.required_snr_for_eb_no_str,   o.required_snr_for_eb_no_str);
    copy_str(out.process_gain_str,             o.process_gain_str);
    copy_str(out.jamming_margin_str,  o.jamming_margin_str);
    copy_str(out.required_js_str,     o.required_js_str);
    out.valid = o.valid;
    return out;
}

// ── Antenna ──────────────────────────────────────────────────────────────────

struct AntennaWrapper {
    ewpresenter::AntennaPresenter presenter;
    EwpAntennaCallback cb = nullptr;
    void* ctx = nullptr;
};

static EwpAntennaOutput to_c(const ewpresenter::AntennaPresenter::Output& o) noexcept {
    EwpAntennaOutput out{};
    copy_str(out.erp_str,                 o.erp_str);
    copy_str(out.beamwidth_from_gain_str, o.beamwidth_from_gain_str);
    copy_str(out.gain_from_beamwidth_str, o.gain_from_beamwidth_str);
    copy_str(out.wavelength_str,          o.wavelength_str);
    out.valid = o.valid;
    return out;
}

// Helper: cast opaque ref to wrapper pointer
template<typename W>
W* cast(void* ref) noexcept { return static_cast<W*>(ref); }

// Convert C++ FieldError to C EwpFieldError (values are identical by design).
static EwpFieldError to_c(ewpresenter::FieldError e) noexcept {
    return static_cast<EwpFieldError>(e);
}

} // namespace

// ============================================================================
// Propagation implementation
// ============================================================================

// ── Reference library lookup helpers (#73) ──────────────────────────────────
// Bounds-checked navigation into refdata's static tables; nullptr for any
// out-of-range index. Used only by the ewp_ref_* functions below.
namespace {
namespace ewp_ref {

inline std::size_t page_count() noexcept {
    return ewpresenter::refdata::pages().size();
}
inline const ewpresenter::refdata::Page* page(std::size_t i) noexcept {
    const auto all = ewpresenter::refdata::pages();
    return i < all.size() ? &all[i] : nullptr;
}
inline const ewpresenter::refdata::Section* section(std::size_t p,
                                                    std::size_t s) noexcept {
    const auto* pg = page(p);
    return (pg && s < pg->section_count) ? &pg->sections[s] : nullptr;
}
inline const ewpresenter::refdata::Row* row(std::size_t p, std::size_t s,
                                            std::size_t r) noexcept {
    const auto* sec = section(p, s);
    return (sec && r < sec->row_count) ? &sec->rows[r] : nullptr;
}

} // namespace ewp_ref
} // namespace

extern "C" {

EwpPropagationRef ewp_propagation_create(void) {
    auto* w = new PropagationWrapper();
    w->presenter.set_on_change([w](const ewpresenter::PropagationPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_propagation_destroy(EwpPropagationRef ref) { delete cast<PropagationWrapper>(ref); }

void ewp_propagation_set_distance(EwpPropagationRef ref, double km)            { cast<PropagationWrapper>(ref)->presenter.set_distance(km); }
void ewp_propagation_set_frequency(EwpPropagationRef ref, double mhz)          { cast<PropagationWrapper>(ref)->presenter.set_frequency(mhz); }
void ewp_propagation_set_tx_height(EwpPropagationRef ref, double m)            { cast<PropagationWrapper>(ref)->presenter.set_tx_height(m); }
void ewp_propagation_set_rx_height(EwpPropagationRef ref, double m)            { cast<PropagationWrapper>(ref)->presenter.set_rx_height(m); }
void ewp_propagation_set_obstruction_height(EwpPropagationRef ref, double m)   { cast<PropagationWrapper>(ref)->presenter.set_obstruction_height(m); }

void ewp_propagation_set_callback(EwpPropagationRef ref, EwpPropagationCallback cb, void* ctx) {
    auto* w = cast<PropagationWrapper>(ref);
    w->cb = cb; w->ctx = ctx;
}

double               ewp_propagation_distance(EwpPropagationRef ref)             { return cast<PropagationWrapper>(ref)->presenter.distance_km(); }
double               ewp_propagation_frequency(EwpPropagationRef ref)            { return cast<PropagationWrapper>(ref)->presenter.frequency_mhz(); }
double               ewp_propagation_tx_height(EwpPropagationRef ref)            { return cast<PropagationWrapper>(ref)->presenter.tx_height_m(); }
double               ewp_propagation_rx_height(EwpPropagationRef ref)            { return cast<PropagationWrapper>(ref)->presenter.rx_height_m(); }
double               ewp_propagation_obstruction_height(EwpPropagationRef ref)   { return cast<PropagationWrapper>(ref)->presenter.obstruction_height_m(); }
EwpPropagationOutput ewp_propagation_output(EwpPropagationRef ref)               { return to_c(cast<PropagationWrapper>(ref)->presenter.output()); }

// ============================================================================
// Link implementation
// ============================================================================

EwpLinkRef ewp_link_create(void) {
    auto* w = new LinkWrapper();
    w->presenter.set_on_change([w](const ewpresenter::LinkPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_link_destroy(EwpLinkRef ref) { delete cast<LinkWrapper>(ref); }

void ewp_link_set_tx_power(EwpLinkRef ref, double dbm)      { cast<LinkWrapper>(ref)->presenter.set_tx_power(dbm); }
void ewp_link_set_tx_gain(EwpLinkRef ref, double db)         { cast<LinkWrapper>(ref)->presenter.set_tx_gain(db); }
void ewp_link_set_rx_gain(EwpLinkRef ref, double db)         { cast<LinkWrapper>(ref)->presenter.set_rx_gain(db); }
void ewp_link_set_distance(EwpLinkRef ref, double km)        { cast<LinkWrapper>(ref)->presenter.set_distance(km); }
void ewp_link_set_tx_height(EwpLinkRef ref, double m)        { cast<LinkWrapper>(ref)->presenter.set_tx_height(m); }
void ewp_link_set_rx_height(EwpLinkRef ref, double m)        { cast<LinkWrapper>(ref)->presenter.set_rx_height(m); }
void ewp_link_set_frequency(EwpLinkRef ref, double mhz)      { cast<LinkWrapper>(ref)->presenter.set_frequency(mhz); }
void ewp_link_set_rx_sensitivity(EwpLinkRef ref, double dbm) { cast<LinkWrapper>(ref)->presenter.set_rx_sensitivity(dbm); }

void ewp_link_set_callback(EwpLinkRef ref, EwpLinkCallback cb, void* ctx) {
    auto* w = cast<LinkWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double        ewp_link_tx_power(EwpLinkRef ref)       { return cast<LinkWrapper>(ref)->presenter.tx_power_dbm(); }
double        ewp_link_tx_gain(EwpLinkRef ref)         { return cast<LinkWrapper>(ref)->presenter.tx_gain_db(); }
double        ewp_link_rx_gain(EwpLinkRef ref)         { return cast<LinkWrapper>(ref)->presenter.rx_gain_db(); }
double        ewp_link_distance(EwpLinkRef ref)        { return cast<LinkWrapper>(ref)->presenter.distance_km(); }
double        ewp_link_tx_height(EwpLinkRef ref)       { return cast<LinkWrapper>(ref)->presenter.tx_height_m(); }
double        ewp_link_rx_height(EwpLinkRef ref)       { return cast<LinkWrapper>(ref)->presenter.rx_height_m(); }
double        ewp_link_frequency(EwpLinkRef ref)       { return cast<LinkWrapper>(ref)->presenter.frequency_mhz(); }
double        ewp_link_rx_sensitivity(EwpLinkRef ref)  { return cast<LinkWrapper>(ref)->presenter.rx_sensitivity_dbm(); }
EwpLinkOutput ewp_link_output(EwpLinkRef ref)          { return to_c(cast<LinkWrapper>(ref)->presenter.output()); }

// ============================================================================
// Receiver implementation
// ============================================================================

EwpReceiverRef ewp_receiver_create(void) {
    auto* w = new ReceiverWrapper();
    w->presenter.set_on_change([w](const ewpresenter::ReceiverPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_receiver_destroy(EwpReceiverRef ref) { delete cast<ReceiverWrapper>(ref); }

void ewp_receiver_set_bandwidth(EwpReceiverRef ref, double mhz)      { cast<ReceiverWrapper>(ref)->presenter.set_bandwidth(mhz); }
void ewp_receiver_set_noise_figure(EwpReceiverRef ref, double db)    { cast<ReceiverWrapper>(ref)->presenter.set_noise_figure(db); }
void ewp_receiver_set_required_snr(EwpReceiverRef ref, double db)    { cast<ReceiverWrapper>(ref)->presenter.set_required_snr(db); }
void ewp_receiver_set_second_order_ip(EwpReceiverRef ref, double dbm){ cast<ReceiverWrapper>(ref)->presenter.set_second_order_ip(dbm); }
void ewp_receiver_set_third_order_ip(EwpReceiverRef ref, double dbm) { cast<ReceiverWrapper>(ref)->presenter.set_third_order_ip(dbm); }
void ewp_receiver_set_adc_bits(EwpReceiverRef ref, int bits)         { cast<ReceiverWrapper>(ref)->presenter.set_adc_bits(bits); }

void ewp_receiver_set_stages(EwpReceiverRef ref, const EwpStageInput* stages, int count) {
    if (count <= 0 || stages == nullptr) {
        cast<ReceiverWrapper>(ref)->presenter.set_stages({});
        return;
    }
    // The presenter keeps at most kMaxStages; read no more than that.
    const auto n = std::min(static_cast<std::size_t>(count),
                            ewpresenter::ReceiverPresenter::kMaxStages);
    std::vector<ewpresenter::ReceiverPresenter::StageInput> v;
    v.reserve(n);
    for (std::size_t i = 0; i < n; ++i)
        v.push_back({stages[i].noise_figure_db, stages[i].gain_db});
    cast<ReceiverWrapper>(ref)->presenter.set_stages(std::move(v));
}

void ewp_receiver_set_callback(EwpReceiverRef ref, EwpReceiverCallback cb, void* ctx) {
    auto* w = cast<ReceiverWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double            ewp_receiver_bandwidth(EwpReceiverRef ref)       { return cast<ReceiverWrapper>(ref)->presenter.bandwidth_mhz(); }
double            ewp_receiver_noise_figure(EwpReceiverRef ref)    { return cast<ReceiverWrapper>(ref)->presenter.noise_figure_db(); }
double            ewp_receiver_required_snr(EwpReceiverRef ref)    { return cast<ReceiverWrapper>(ref)->presenter.required_snr_db(); }
double            ewp_receiver_second_order_ip(EwpReceiverRef ref) { return cast<ReceiverWrapper>(ref)->presenter.second_order_ip_dbm(); }
double            ewp_receiver_third_order_ip(EwpReceiverRef ref)  { return cast<ReceiverWrapper>(ref)->presenter.third_order_ip_dbm(); }
int               ewp_receiver_adc_bits(EwpReceiverRef ref)        { return cast<ReceiverWrapper>(ref)->presenter.adc_bits(); }

int ewp_receiver_stage_count(EwpReceiverRef ref) {
    return static_cast<int>(cast<ReceiverWrapper>(ref)->presenter.stages().size());
}
EwpStageInput ewp_receiver_stage(EwpReceiverRef ref, int index) {
    if (index < 0) return {};
    const auto& stages = cast<ReceiverWrapper>(ref)->presenter.stages();
    const auto  idx    = static_cast<std::size_t>(index);
    if (idx >= stages.size()) return {};
    return {stages[idx].noise_figure_db, stages[idx].gain_db};
}
EwpReceiverOutput ewp_receiver_output(EwpReceiverRef ref) { return to_c(cast<ReceiverWrapper>(ref)->presenter.output()); }

// ============================================================================
// Jamming implementation
// ============================================================================

EwpJammingRef ewp_jamming_create(void) {
    auto* w = new JammingWrapper();
    w->presenter.set_on_change([w](const ewpresenter::JammingPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_jamming_destroy(EwpJammingRef ref) { delete cast<JammingWrapper>(ref); }

void ewp_jamming_set_signal_erp(EwpJammingRef ref, double dbm)    { cast<JammingWrapper>(ref)->presenter.set_signal_erp(dbm); }
void ewp_jamming_set_jammer_erp(EwpJammingRef ref, double dbm)    { cast<JammingWrapper>(ref)->presenter.set_jammer_erp(dbm); }
void ewp_jamming_set_signal_dist(EwpJammingRef ref, double km)    { cast<JammingWrapper>(ref)->presenter.set_signal_to_rx_dist(km); }
void ewp_jamming_set_jammer_dist(EwpJammingRef ref, double km)    { cast<JammingWrapper>(ref)->presenter.set_jammer_to_rx_dist(km); }
void ewp_jamming_set_signal_height(EwpJammingRef ref, double m)   { cast<JammingWrapper>(ref)->presenter.set_signal_tx_height(m); }
void ewp_jamming_set_jammer_height(EwpJammingRef ref, double m)   { cast<JammingWrapper>(ref)->presenter.set_jammer_height(m); }
void ewp_jamming_set_rx_height(EwpJammingRef ref, double m)       { cast<JammingWrapper>(ref)->presenter.set_rx_height(m); }
void ewp_jamming_set_frequency(EwpJammingRef ref, double mhz)     { cast<JammingWrapper>(ref)->presenter.set_frequency(mhz); }
void ewp_jamming_set_rx_gain_signal(EwpJammingRef ref, double db) { cast<JammingWrapper>(ref)->presenter.set_rx_gain_signal(db); }
void ewp_jamming_set_rx_gain_jammer(EwpJammingRef ref, double db) { cast<JammingWrapper>(ref)->presenter.set_rx_gain_jammer(db); }
void ewp_jamming_set_signal_bandwidth(EwpJammingRef ref, double mhz){ cast<JammingWrapper>(ref)->presenter.set_signal_bandwidth(mhz); }
void ewp_jamming_set_hop_range(EwpJammingRef ref, double mhz)     { cast<JammingWrapper>(ref)->presenter.set_hop_range(mhz); }
void ewp_jamming_set_js_threshold(EwpJammingRef ref, double db)   { cast<JammingWrapper>(ref)->presenter.set_js_threshold(db); }

void ewp_jamming_set_callback(EwpJammingRef ref, EwpJammingCallback cb, void* ctx) {
    auto* w = cast<JammingWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double           ewp_jamming_signal_erp(EwpJammingRef ref)       { return cast<JammingWrapper>(ref)->presenter.signal_erp_dbm(); }
double           ewp_jamming_jammer_erp(EwpJammingRef ref)       { return cast<JammingWrapper>(ref)->presenter.jammer_erp_dbm(); }
double           ewp_jamming_signal_dist(EwpJammingRef ref)      { return cast<JammingWrapper>(ref)->presenter.signal_to_rx_dist_km(); }
double           ewp_jamming_jammer_dist(EwpJammingRef ref)      { return cast<JammingWrapper>(ref)->presenter.jammer_to_rx_dist_km(); }
double           ewp_jamming_signal_height(EwpJammingRef ref)    { return cast<JammingWrapper>(ref)->presenter.signal_tx_height_m(); }
double           ewp_jamming_jammer_height(EwpJammingRef ref)    { return cast<JammingWrapper>(ref)->presenter.jammer_height_m(); }
double           ewp_jamming_rx_height(EwpJammingRef ref)        { return cast<JammingWrapper>(ref)->presenter.rx_height_m(); }
double           ewp_jamming_frequency(EwpJammingRef ref)        { return cast<JammingWrapper>(ref)->presenter.frequency_mhz(); }
double           ewp_jamming_rx_gain_signal(EwpJammingRef ref)   { return cast<JammingWrapper>(ref)->presenter.rx_gain_signal_db(); }
double           ewp_jamming_rx_gain_jammer(EwpJammingRef ref)   { return cast<JammingWrapper>(ref)->presenter.rx_gain_jammer_db(); }
double           ewp_jamming_signal_bandwidth(EwpJammingRef ref) { return cast<JammingWrapper>(ref)->presenter.signal_bandwidth_mhz(); }
double           ewp_jamming_hop_range(EwpJammingRef ref)        { return cast<JammingWrapper>(ref)->presenter.hop_range_mhz(); }
double           ewp_jamming_js_threshold(EwpJammingRef ref)     { return cast<JammingWrapper>(ref)->presenter.js_threshold_db(); }
EwpJammingOutput ewp_jamming_output(EwpJammingRef ref)           { return to_c(cast<JammingWrapper>(ref)->presenter.output()); }

// ============================================================================
// Location implementation
// ============================================================================

EwpLocationRef ewp_location_create(void) {
    auto* w = new LocationWrapper();
    w->presenter.set_on_change([w](const ewpresenter::LocationPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_location_destroy(EwpLocationRef ref) { delete cast<LocationWrapper>(ref); }

void ewp_location_set_rms_bearing_error(EwpLocationRef ref, double deg){ cast<LocationWrapper>(ref)->presenter.set_rms_bearing_error(deg); }
void ewp_location_set_aoa_range(EwpLocationRef ref, double km)         { cast<LocationWrapper>(ref)->presenter.set_aoa_range(km); }
void ewp_location_set_rms_time_error(EwpLocationRef ref, double ns)    { cast<LocationWrapper>(ref)->presenter.set_rms_time_error(ns); }
void ewp_location_set_baseline(EwpLocationRef ref, double km)          { cast<LocationWrapper>(ref)->presenter.set_baseline(km); }
void ewp_location_set_semi_major(EwpLocationRef ref, double km)        { cast<LocationWrapper>(ref)->presenter.set_semi_major(km); }
void ewp_location_set_semi_minor(EwpLocationRef ref, double km)        { cast<LocationWrapper>(ref)->presenter.set_semi_minor(km); }

void ewp_location_set_callback(EwpLocationRef ref, EwpLocationCallback cb, void* ctx) {
    auto* w = cast<LocationWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double            ewp_location_rms_bearing_error(EwpLocationRef ref) { return cast<LocationWrapper>(ref)->presenter.rms_bearing_error_deg(); }
double            ewp_location_aoa_range(EwpLocationRef ref)         { return cast<LocationWrapper>(ref)->presenter.aoa_range_km(); }
double            ewp_location_rms_time_error(EwpLocationRef ref)    { return cast<LocationWrapper>(ref)->presenter.rms_time_error_ns(); }
double            ewp_location_baseline(EwpLocationRef ref)          { return cast<LocationWrapper>(ref)->presenter.baseline_km(); }
double            ewp_location_semi_major(EwpLocationRef ref)        { return cast<LocationWrapper>(ref)->presenter.semi_major_km(); }
double            ewp_location_semi_minor(EwpLocationRef ref)        { return cast<LocationWrapper>(ref)->presenter.semi_minor_km(); }
EwpLocationOutput ewp_location_output(EwpLocationRef ref)            { return to_c(cast<LocationWrapper>(ref)->presenter.output()); }

// ============================================================================
// Radar implementation
// ============================================================================

EwpRadarRef ewp_radar_create(void) {
    auto* w = new RadarWrapper();
    w->presenter.set_on_change([w](const ewpresenter::RadarPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_radar_destroy(EwpRadarRef ref) { delete cast<RadarWrapper>(ref); }

void ewp_radar_set_tx_power(EwpRadarRef ref, double dbm)     { cast<RadarWrapper>(ref)->presenter.set_tx_power(dbm); }
void ewp_radar_set_antenna_gain(EwpRadarRef ref, double dbi) { cast<RadarWrapper>(ref)->presenter.set_antenna_gain(dbi); }
void ewp_radar_set_target_rcs(EwpRadarRef ref, double dbsm)  { cast<RadarWrapper>(ref)->presenter.set_target_rcs(dbsm); }
void ewp_radar_set_frequency(EwpRadarRef ref, double mhz)    { cast<RadarWrapper>(ref)->presenter.set_frequency(mhz); }
void ewp_radar_set_system_losses(EwpRadarRef ref, double db)  { cast<RadarWrapper>(ref)->presenter.set_system_losses(db); }
void ewp_radar_set_noise_figure(EwpRadarRef ref, double db)  { cast<RadarWrapper>(ref)->presenter.set_noise_figure(db); }
void ewp_radar_set_bandwidth(EwpRadarRef ref, double mhz)    { cast<RadarWrapper>(ref)->presenter.set_bandwidth(mhz); }
void ewp_radar_set_required_snr(EwpRadarRef ref, double db)  { cast<RadarWrapper>(ref)->presenter.set_required_snr(db); }
void ewp_radar_set_time_bandwidth(EwpRadarRef ref, double tb){ cast<RadarWrapper>(ref)->presenter.set_time_bandwidth_product(tb); }
void ewp_radar_set_num_pulses(EwpRadarRef ref, int n)        { cast<RadarWrapper>(ref)->presenter.set_num_pulses(n); }

void ewp_radar_set_callback(EwpRadarRef ref, EwpRadarCallback cb, void* ctx) {
    auto* w = cast<RadarWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double         ewp_radar_tx_power(EwpRadarRef ref)      { return cast<RadarWrapper>(ref)->presenter.tx_power_dbm(); }
double         ewp_radar_antenna_gain(EwpRadarRef ref)  { return cast<RadarWrapper>(ref)->presenter.antenna_gain_dbi(); }
double         ewp_radar_target_rcs(EwpRadarRef ref)    { return cast<RadarWrapper>(ref)->presenter.target_rcs_dbsm(); }
double         ewp_radar_frequency(EwpRadarRef ref)     { return cast<RadarWrapper>(ref)->presenter.frequency_mhz(); }
double         ewp_radar_system_losses(EwpRadarRef ref) { return cast<RadarWrapper>(ref)->presenter.system_losses_db(); }
double         ewp_radar_noise_figure(EwpRadarRef ref)  { return cast<RadarWrapper>(ref)->presenter.noise_figure_db(); }
double         ewp_radar_bandwidth(EwpRadarRef ref)     { return cast<RadarWrapper>(ref)->presenter.bandwidth_mhz(); }
double         ewp_radar_required_snr(EwpRadarRef ref)  { return cast<RadarWrapper>(ref)->presenter.required_snr_db(); }
double         ewp_radar_time_bandwidth(EwpRadarRef ref){ return cast<RadarWrapper>(ref)->presenter.time_bandwidth_product(); }
int            ewp_radar_num_pulses(EwpRadarRef ref)    { return cast<RadarWrapper>(ref)->presenter.num_pulses(); }
EwpRadarOutput ewp_radar_output(EwpRadarRef ref)        { return to_c(cast<RadarWrapper>(ref)->presenter.output()); }

// ============================================================================
// Detection implementation
// ============================================================================

EwpDetectionRef ewp_detection_create(void) {
    auto* w = new DetectionWrapper();
    w->presenter.set_on_change([w](const ewpresenter::DetectionPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_detection_destroy(EwpDetectionRef ref) { delete cast<DetectionWrapper>(ref); }

void ewp_detection_set_pd(EwpDetectionRef ref, double pd)          { cast<DetectionWrapper>(ref)->presenter.set_pd(pd); }
void ewp_detection_set_pfa_exponent(EwpDetectionRef ref, double x) { cast<DetectionWrapper>(ref)->presenter.set_pfa_exponent(x); }
void ewp_detection_set_num_pulses(EwpDetectionRef ref, int n)      { cast<DetectionWrapper>(ref)->presenter.set_num_pulses(n); }
void ewp_detection_set_swerling_case(EwpDetectionRef ref, int c)   { cast<DetectionWrapper>(ref)->presenter.set_swerling_case(c); }
void ewp_detection_set_beamwidth(EwpDetectionRef ref, double deg)  { cast<DetectionWrapper>(ref)->presenter.set_beamwidth(deg); }
void ewp_detection_set_scan_rate(EwpDetectionRef ref, double deg_s){ cast<DetectionWrapper>(ref)->presenter.set_scan_rate(deg_s); }
void ewp_detection_set_prf(EwpDetectionRef ref, double hz)         { cast<DetectionWrapper>(ref)->presenter.set_prf(hz); }
void ewp_detection_set_bandwidth(EwpDetectionRef ref, double mhz)  { cast<DetectionWrapper>(ref)->presenter.set_bandwidth(mhz); }
void ewp_detection_set_callback(EwpDetectionRef ref, EwpDetectionCallback cb, void* ctx) {
    auto* w = cast<DetectionWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double             ewp_detection_pd(EwpDetectionRef ref)            { return cast<DetectionWrapper>(ref)->presenter.pd(); }
double             ewp_detection_pfa_exponent(EwpDetectionRef ref)  { return cast<DetectionWrapper>(ref)->presenter.pfa_exponent(); }
int                ewp_detection_num_pulses(EwpDetectionRef ref)    { return cast<DetectionWrapper>(ref)->presenter.num_pulses(); }
int                ewp_detection_swerling_case(EwpDetectionRef ref) { return cast<DetectionWrapper>(ref)->presenter.swerling_case(); }
double             ewp_detection_beamwidth(EwpDetectionRef ref)     { return cast<DetectionWrapper>(ref)->presenter.beamwidth_deg(); }
double             ewp_detection_scan_rate(EwpDetectionRef ref)     { return cast<DetectionWrapper>(ref)->presenter.scan_rate_deg_s(); }
double             ewp_detection_prf(EwpDetectionRef ref)           { return cast<DetectionWrapper>(ref)->presenter.prf_hz(); }
double             ewp_detection_bandwidth(EwpDetectionRef ref)     { return cast<DetectionWrapper>(ref)->presenter.bandwidth_mhz(); }
EwpDetectionOutput ewp_detection_output(EwpDetectionRef ref)        { return to_c(cast<DetectionWrapper>(ref)->presenter.output()); }

// ============================================================================
// Doppler & Resolution implementation
// ============================================================================

EwpDopplerRef ewp_doppler_create(void) {
    auto* w = new DopplerWrapper();
    w->presenter.set_on_change([w](const ewpresenter::DopplerPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_doppler_destroy(EwpDopplerRef ref) { delete cast<DopplerWrapper>(ref); }

void ewp_doppler_set_frequency(EwpDopplerRef ref, double mhz)    { cast<DopplerWrapper>(ref)->presenter.set_frequency(mhz); }
void ewp_doppler_set_radial_speed(EwpDopplerRef ref, double m_s) { cast<DopplerWrapper>(ref)->presenter.set_radial_speed(m_s); }
void ewp_doppler_set_prf(EwpDopplerRef ref, double hz)           { cast<DopplerWrapper>(ref)->presenter.set_prf(hz); }
void ewp_doppler_set_bandwidth(EwpDopplerRef ref, double mhz)    { cast<DopplerWrapper>(ref)->presenter.set_bandwidth(mhz); }
void ewp_doppler_set_target_range(EwpDopplerRef ref, double km)  { cast<DopplerWrapper>(ref)->presenter.set_target_range(km); }
void ewp_doppler_set_beamwidth_az(EwpDopplerRef ref, double deg) { cast<DopplerWrapper>(ref)->presenter.set_beamwidth_az(deg); }
void ewp_doppler_set_beamwidth_el(EwpDopplerRef ref, double deg) { cast<DopplerWrapper>(ref)->presenter.set_beamwidth_el(deg); }
void ewp_doppler_set_callback(EwpDopplerRef ref, EwpDopplerCallback cb, void* ctx) {
    auto* w = cast<DopplerWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double           ewp_doppler_frequency(EwpDopplerRef ref)    { return cast<DopplerWrapper>(ref)->presenter.frequency_mhz(); }
double           ewp_doppler_radial_speed(EwpDopplerRef ref) { return cast<DopplerWrapper>(ref)->presenter.radial_speed_m_s(); }
double           ewp_doppler_prf(EwpDopplerRef ref)          { return cast<DopplerWrapper>(ref)->presenter.prf_hz(); }
double           ewp_doppler_bandwidth(EwpDopplerRef ref)    { return cast<DopplerWrapper>(ref)->presenter.bandwidth_mhz(); }
double           ewp_doppler_target_range(EwpDopplerRef ref) { return cast<DopplerWrapper>(ref)->presenter.target_range_km(); }
double           ewp_doppler_beamwidth_az(EwpDopplerRef ref) { return cast<DopplerWrapper>(ref)->presenter.beamwidth_az_deg(); }
double           ewp_doppler_beamwidth_el(EwpDopplerRef ref) { return cast<DopplerWrapper>(ref)->presenter.beamwidth_el_deg(); }
EwpDopplerOutput ewp_doppler_output(EwpDopplerRef ref)       { return to_c(cast<DopplerWrapper>(ref)->presenter.output()); }

// ============================================================================
// Radar Jamming implementation
// ============================================================================

EwpRadarJammingRef ewp_radar_jamming_create(void) {
    auto* w = new RadarJammingWrapper();
    w->presenter.set_on_change([w](const ewpresenter::RadarJammingPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_radar_jamming_destroy(EwpRadarJammingRef ref) { delete cast<RadarJammingWrapper>(ref); }

void ewp_radar_jamming_set_geometry(EwpRadarJammingRef ref, int g)          { cast<RadarJammingWrapper>(ref)->presenter.set_geometry(g); }
void ewp_radar_jamming_set_radar_erp(EwpRadarJammingRef ref, double dbm)    { cast<RadarJammingWrapper>(ref)->presenter.set_radar_erp(dbm); }
void ewp_radar_jamming_set_jammer_erp(EwpRadarJammingRef ref, double dbm)   { cast<RadarJammingWrapper>(ref)->presenter.set_jammer_erp(dbm); }
void ewp_radar_jamming_set_target_rcs(EwpRadarJammingRef ref, double dbsm)  { cast<RadarJammingWrapper>(ref)->presenter.set_target_rcs(dbsm); }
void ewp_radar_jamming_set_target_range(EwpRadarJammingRef ref, double km)  { cast<RadarJammingWrapper>(ref)->presenter.set_target_range(km); }
void ewp_radar_jamming_set_jammer_range(EwpRadarJammingRef ref, double km)  { cast<RadarJammingWrapper>(ref)->presenter.set_jammer_range(km); }
void ewp_radar_jamming_set_mainbeam_gain(EwpRadarJammingRef ref, double db) { cast<RadarJammingWrapper>(ref)->presenter.set_mainbeam_gain(db); }
void ewp_radar_jamming_set_sidelobe_gain(EwpRadarJammingRef ref, double db) { cast<RadarJammingWrapper>(ref)->presenter.set_sidelobe_gain(db); }
void ewp_radar_jamming_set_js_threshold(EwpRadarJammingRef ref, double db)  { cast<RadarJammingWrapper>(ref)->presenter.set_js_threshold(db); }
void ewp_radar_jamming_set_callback(EwpRadarJammingRef ref, EwpRadarJammingCallback cb, void* ctx) {
    auto* w = cast<RadarJammingWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

int    ewp_radar_jamming_geometry(EwpRadarJammingRef ref)      { return cast<RadarJammingWrapper>(ref)->presenter.geometry(); }
double ewp_radar_jamming_radar_erp(EwpRadarJammingRef ref)     { return cast<RadarJammingWrapper>(ref)->presenter.radar_erp_dbm(); }
double ewp_radar_jamming_jammer_erp(EwpRadarJammingRef ref)    { return cast<RadarJammingWrapper>(ref)->presenter.jammer_erp_dbm(); }
double ewp_radar_jamming_target_rcs(EwpRadarJammingRef ref)    { return cast<RadarJammingWrapper>(ref)->presenter.target_rcs_dbsm(); }
double ewp_radar_jamming_target_range(EwpRadarJammingRef ref)  { return cast<RadarJammingWrapper>(ref)->presenter.target_range_km(); }
double ewp_radar_jamming_jammer_range(EwpRadarJammingRef ref)  { return cast<RadarJammingWrapper>(ref)->presenter.jammer_range_km(); }
double ewp_radar_jamming_mainbeam_gain(EwpRadarJammingRef ref) { return cast<RadarJammingWrapper>(ref)->presenter.mainbeam_gain_db(); }
double ewp_radar_jamming_sidelobe_gain(EwpRadarJammingRef ref) { return cast<RadarJammingWrapper>(ref)->presenter.sidelobe_gain_db(); }
double ewp_radar_jamming_js_threshold(EwpRadarJammingRef ref)  { return cast<RadarJammingWrapper>(ref)->presenter.js_threshold_db(); }
EwpFieldError ewp_radar_jamming_geometry_error(EwpRadarJammingRef ref)      { return to_c(cast<RadarJammingWrapper>(ref)->presenter.geometry_error()); }
EwpFieldError ewp_radar_jamming_radar_erp_error(EwpRadarJammingRef ref)     { return to_c(cast<RadarJammingWrapper>(ref)->presenter.radar_erp_error()); }
EwpFieldError ewp_radar_jamming_jammer_erp_error(EwpRadarJammingRef ref)    { return to_c(cast<RadarJammingWrapper>(ref)->presenter.jammer_erp_error()); }
EwpFieldError ewp_radar_jamming_target_rcs_error(EwpRadarJammingRef ref)    { return to_c(cast<RadarJammingWrapper>(ref)->presenter.target_rcs_error()); }
EwpFieldError ewp_radar_jamming_target_range_error(EwpRadarJammingRef ref)  { return to_c(cast<RadarJammingWrapper>(ref)->presenter.target_range_error()); }
EwpFieldError ewp_radar_jamming_jammer_range_error(EwpRadarJammingRef ref)  { return to_c(cast<RadarJammingWrapper>(ref)->presenter.jammer_range_error()); }
EwpFieldError ewp_radar_jamming_mainbeam_gain_error(EwpRadarJammingRef ref) { return to_c(cast<RadarJammingWrapper>(ref)->presenter.mainbeam_gain_error()); }
EwpFieldError ewp_radar_jamming_sidelobe_gain_error(EwpRadarJammingRef ref) { return to_c(cast<RadarJammingWrapper>(ref)->presenter.sidelobe_gain_error()); }
EwpFieldError ewp_radar_jamming_js_threshold_error(EwpRadarJammingRef ref)  { return to_c(cast<RadarJammingWrapper>(ref)->presenter.js_threshold_error()); }
EwpRadarJammingOutput ewp_radar_jamming_output(EwpRadarJammingRef ref)      { return to_c(cast<RadarJammingWrapper>(ref)->presenter.output()); }

// ============================================================================
// Digital implementation
// ============================================================================

EwpDigitalRef ewp_digital_create(void) {
    auto* w = new DigitalWrapper();
    w->presenter.set_on_change([w](const ewpresenter::DigitalPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_digital_destroy(EwpDigitalRef ref) { delete cast<DigitalWrapper>(ref); }

void ewp_digital_set_snr(EwpDigitalRef ref, double db)                { cast<DigitalWrapper>(ref)->presenter.set_snr(db); }
void ewp_digital_set_bandwidth(EwpDigitalRef ref, double mhz)         { cast<DigitalWrapper>(ref)->presenter.set_bandwidth(mhz); }
void ewp_digital_set_data_rate(EwpDigitalRef ref, double mbps)        { cast<DigitalWrapper>(ref)->presenter.set_data_rate(mbps); }
void ewp_digital_set_chip_rate(EwpDigitalRef ref, double mcps)        { cast<DigitalWrapper>(ref)->presenter.set_chip_rate(mcps); }
void ewp_digital_set_required_eb_no(EwpDigitalRef ref, double db)     { cast<DigitalWrapper>(ref)->presenter.set_required_eb_no(db); }
void ewp_digital_set_implementation_loss(EwpDigitalRef ref, double db){ cast<DigitalWrapper>(ref)->presenter.set_implementation_loss(db); }

void ewp_digital_set_callback(EwpDigitalRef ref, EwpDigitalCallback cb, void* ctx) {
    auto* w = cast<DigitalWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double           ewp_digital_snr(EwpDigitalRef ref)                { return cast<DigitalWrapper>(ref)->presenter.snr_db(); }
double           ewp_digital_bandwidth(EwpDigitalRef ref)          { return cast<DigitalWrapper>(ref)->presenter.bandwidth_mhz(); }
double           ewp_digital_data_rate(EwpDigitalRef ref)          { return cast<DigitalWrapper>(ref)->presenter.data_rate_mhz(); }
double           ewp_digital_chip_rate(EwpDigitalRef ref)          { return cast<DigitalWrapper>(ref)->presenter.chip_rate_mhz(); }
double           ewp_digital_required_eb_no(EwpDigitalRef ref)     { return cast<DigitalWrapper>(ref)->presenter.required_eb_no_db(); }
double           ewp_digital_implementation_loss(EwpDigitalRef ref){ return cast<DigitalWrapper>(ref)->presenter.implementation_loss_db(); }
EwpDigitalOutput ewp_digital_output(EwpDigitalRef ref)             { return to_c(cast<DigitalWrapper>(ref)->presenter.output()); }

// ============================================================================
// Antenna implementation
// ============================================================================

EwpAntennaRef ewp_antenna_create(void) {
    auto* w = new AntennaWrapper();
    w->presenter.set_on_change([w](const ewpresenter::AntennaPresenter::Output& o) {
        if (w->cb) w->cb(to_c(o), w->ctx);
    });
    return w;
}
void ewp_antenna_destroy(EwpAntennaRef ref) { delete cast<AntennaWrapper>(ref); }

void ewp_antenna_set_gain(EwpAntennaRef ref, double dbi)       { cast<AntennaWrapper>(ref)->presenter.set_gain(dbi); }
void ewp_antenna_set_az_beamwidth(EwpAntennaRef ref, double deg){ cast<AntennaWrapper>(ref)->presenter.set_az_beamwidth(deg); }
void ewp_antenna_set_el_beamwidth(EwpAntennaRef ref, double deg){ cast<AntennaWrapper>(ref)->presenter.set_el_beamwidth(deg); }
void ewp_antenna_set_tx_power(EwpAntennaRef ref, double dbm)   { cast<AntennaWrapper>(ref)->presenter.set_tx_power(dbm); }
void ewp_antenna_set_frequency(EwpAntennaRef ref, double mhz)  { cast<AntennaWrapper>(ref)->presenter.set_frequency(mhz); }

void ewp_antenna_set_callback(EwpAntennaRef ref, EwpAntennaCallback cb, void* ctx) {
    auto* w = cast<AntennaWrapper>(ref); w->cb = cb; w->ctx = ctx;
}

double           ewp_antenna_gain(EwpAntennaRef ref)         { return cast<AntennaWrapper>(ref)->presenter.gain_dbi(); }
double           ewp_antenna_az_beamwidth(EwpAntennaRef ref) { return cast<AntennaWrapper>(ref)->presenter.az_beamwidth_deg(); }
double           ewp_antenna_el_beamwidth(EwpAntennaRef ref) { return cast<AntennaWrapper>(ref)->presenter.el_beamwidth_deg(); }
double           ewp_antenna_tx_power(EwpAntennaRef ref)     { return cast<AntennaWrapper>(ref)->presenter.tx_power_dbm(); }
double           ewp_antenna_frequency(EwpAntennaRef ref)    { return cast<AntennaWrapper>(ref)->presenter.frequency_mhz(); }
EwpAntennaOutput ewp_antenna_output(EwpAntennaRef ref)       { return to_c(cast<AntennaWrapper>(ref)->presenter.output()); }

// ============================================================================
// Per-field error accessors
// ============================================================================

// Propagation
EwpFieldError ewp_propagation_distance_error(EwpPropagationRef ref)           { return to_c(cast<PropagationWrapper>(ref)->presenter.distance_error()); }
EwpFieldError ewp_propagation_frequency_error(EwpPropagationRef ref)          { return to_c(cast<PropagationWrapper>(ref)->presenter.frequency_error()); }
EwpFieldError ewp_propagation_tx_height_error(EwpPropagationRef ref)          { return to_c(cast<PropagationWrapper>(ref)->presenter.tx_height_error()); }
EwpFieldError ewp_propagation_rx_height_error(EwpPropagationRef ref)          { return to_c(cast<PropagationWrapper>(ref)->presenter.rx_height_error()); }
EwpFieldError ewp_propagation_obstruction_height_error(EwpPropagationRef ref) { return to_c(cast<PropagationWrapper>(ref)->presenter.obstruction_height_error()); }
// Link
EwpFieldError ewp_link_tx_power_error(EwpLinkRef ref)      { return to_c(cast<LinkWrapper>(ref)->presenter.tx_power_error()); }
EwpFieldError ewp_link_tx_gain_error(EwpLinkRef ref)        { return to_c(cast<LinkWrapper>(ref)->presenter.tx_gain_error()); }
EwpFieldError ewp_link_rx_gain_error(EwpLinkRef ref)        { return to_c(cast<LinkWrapper>(ref)->presenter.rx_gain_error()); }
EwpFieldError ewp_link_distance_error(EwpLinkRef ref)       { return to_c(cast<LinkWrapper>(ref)->presenter.distance_error()); }
EwpFieldError ewp_link_tx_height_error(EwpLinkRef ref)      { return to_c(cast<LinkWrapper>(ref)->presenter.tx_height_error()); }
EwpFieldError ewp_link_rx_height_error(EwpLinkRef ref)      { return to_c(cast<LinkWrapper>(ref)->presenter.rx_height_error()); }
EwpFieldError ewp_link_frequency_error(EwpLinkRef ref)      { return to_c(cast<LinkWrapper>(ref)->presenter.frequency_error()); }
EwpFieldError ewp_link_rx_sensitivity_error(EwpLinkRef ref) { return to_c(cast<LinkWrapper>(ref)->presenter.rx_sensitivity_error()); }
// Receiver
EwpFieldError ewp_receiver_bandwidth_error(EwpReceiverRef ref)       { return to_c(cast<ReceiverWrapper>(ref)->presenter.bandwidth_error()); }
EwpFieldError ewp_receiver_noise_figure_error(EwpReceiverRef ref)    { return to_c(cast<ReceiverWrapper>(ref)->presenter.noise_figure_error()); }
EwpFieldError ewp_receiver_required_snr_error(EwpReceiverRef ref)    { return to_c(cast<ReceiverWrapper>(ref)->presenter.required_snr_error()); }
EwpFieldError ewp_receiver_second_order_ip_error(EwpReceiverRef ref) { return to_c(cast<ReceiverWrapper>(ref)->presenter.second_order_ip_error()); }
EwpFieldError ewp_receiver_third_order_ip_error(EwpReceiverRef ref)  { return to_c(cast<ReceiverWrapper>(ref)->presenter.third_order_ip_error()); }
EwpFieldError ewp_receiver_adc_bits_error(EwpReceiverRef ref)        { return to_c(cast<ReceiverWrapper>(ref)->presenter.adc_bits_error()); }
EwpFieldError ewp_receiver_stage_nf_error(EwpReceiverRef ref)        { return to_c(cast<ReceiverWrapper>(ref)->presenter.stage_nf_error()); }
// Jamming
EwpFieldError ewp_jamming_signal_erp_error(EwpJammingRef ref)        { return to_c(cast<JammingWrapper>(ref)->presenter.signal_erp_error()); }
EwpFieldError ewp_jamming_jammer_erp_error(EwpJammingRef ref)        { return to_c(cast<JammingWrapper>(ref)->presenter.jammer_erp_error()); }
EwpFieldError ewp_jamming_signal_dist_error(EwpJammingRef ref)       { return to_c(cast<JammingWrapper>(ref)->presenter.signal_to_rx_dist_error()); }
EwpFieldError ewp_jamming_jammer_dist_error(EwpJammingRef ref)       { return to_c(cast<JammingWrapper>(ref)->presenter.jammer_to_rx_dist_error()); }
EwpFieldError ewp_jamming_signal_height_error(EwpJammingRef ref)     { return to_c(cast<JammingWrapper>(ref)->presenter.signal_tx_height_error()); }
EwpFieldError ewp_jamming_jammer_height_error(EwpJammingRef ref)     { return to_c(cast<JammingWrapper>(ref)->presenter.jammer_height_error()); }
EwpFieldError ewp_jamming_rx_height_error(EwpJammingRef ref)         { return to_c(cast<JammingWrapper>(ref)->presenter.rx_height_error()); }
EwpFieldError ewp_jamming_frequency_error(EwpJammingRef ref)         { return to_c(cast<JammingWrapper>(ref)->presenter.frequency_error()); }
EwpFieldError ewp_jamming_rx_gain_signal_error(EwpJammingRef ref)    { return to_c(cast<JammingWrapper>(ref)->presenter.rx_gain_signal_error()); }
EwpFieldError ewp_jamming_rx_gain_jammer_error(EwpJammingRef ref)    { return to_c(cast<JammingWrapper>(ref)->presenter.rx_gain_jammer_error()); }
EwpFieldError ewp_jamming_signal_bandwidth_error(EwpJammingRef ref)  { return to_c(cast<JammingWrapper>(ref)->presenter.signal_bandwidth_error()); }
EwpFieldError ewp_jamming_hop_range_error(EwpJammingRef ref)         { return to_c(cast<JammingWrapper>(ref)->presenter.hop_range_error()); }
EwpFieldError ewp_jamming_js_threshold_error(EwpJammingRef ref)      { return to_c(cast<JammingWrapper>(ref)->presenter.js_threshold_error()); }
// Location
EwpFieldError ewp_location_rms_bearing_field_error(EwpLocationRef ref) { return to_c(cast<LocationWrapper>(ref)->presenter.rms_bearing_error()); }
EwpFieldError ewp_location_aoa_range_error(EwpLocationRef ref)         { return to_c(cast<LocationWrapper>(ref)->presenter.aoa_range_error()); }
EwpFieldError ewp_location_rms_time_field_error(EwpLocationRef ref)    { return to_c(cast<LocationWrapper>(ref)->presenter.rms_time_error()); }
EwpFieldError ewp_location_baseline_error(EwpLocationRef ref)          { return to_c(cast<LocationWrapper>(ref)->presenter.baseline_error()); }
EwpFieldError ewp_location_semi_major_error(EwpLocationRef ref)        { return to_c(cast<LocationWrapper>(ref)->presenter.semi_major_error()); }
EwpFieldError ewp_location_semi_minor_error(EwpLocationRef ref)        { return to_c(cast<LocationWrapper>(ref)->presenter.semi_minor_error()); }
EwpFieldError ewp_location_eep_axis_error(EwpLocationRef ref)          { return to_c(cast<LocationWrapper>(ref)->presenter.eep_axis_error()); }
// Radar
EwpFieldError ewp_radar_tx_power_error(EwpRadarRef ref)      { return to_c(cast<RadarWrapper>(ref)->presenter.tx_power_error()); }
EwpFieldError ewp_radar_antenna_gain_error(EwpRadarRef ref)  { return to_c(cast<RadarWrapper>(ref)->presenter.antenna_gain_error()); }
EwpFieldError ewp_radar_target_rcs_error(EwpRadarRef ref)    { return to_c(cast<RadarWrapper>(ref)->presenter.target_rcs_error()); }
EwpFieldError ewp_radar_frequency_error(EwpRadarRef ref)     { return to_c(cast<RadarWrapper>(ref)->presenter.frequency_error()); }
EwpFieldError ewp_radar_system_losses_error(EwpRadarRef ref) { return to_c(cast<RadarWrapper>(ref)->presenter.system_losses_error()); }
EwpFieldError ewp_radar_noise_figure_error(EwpRadarRef ref)  { return to_c(cast<RadarWrapper>(ref)->presenter.noise_figure_error()); }
EwpFieldError ewp_radar_bandwidth_error(EwpRadarRef ref)     { return to_c(cast<RadarWrapper>(ref)->presenter.bandwidth_error()); }
EwpFieldError ewp_radar_required_snr_error(EwpRadarRef ref)  { return to_c(cast<RadarWrapper>(ref)->presenter.required_snr_error()); }
EwpFieldError ewp_radar_time_bandwidth_error(EwpRadarRef ref){ return to_c(cast<RadarWrapper>(ref)->presenter.time_bandwidth_product_error()); }
EwpFieldError ewp_radar_num_pulses_error(EwpRadarRef ref)    { return to_c(cast<RadarWrapper>(ref)->presenter.num_pulses_error()); }

EwpFieldError ewp_detection_pd_error(EwpDetectionRef ref)            { return to_c(cast<DetectionWrapper>(ref)->presenter.pd_error()); }
EwpFieldError ewp_detection_pfa_exponent_error(EwpDetectionRef ref)  { return to_c(cast<DetectionWrapper>(ref)->presenter.pfa_exponent_error()); }
EwpFieldError ewp_detection_num_pulses_error(EwpDetectionRef ref)    { return to_c(cast<DetectionWrapper>(ref)->presenter.num_pulses_error()); }
EwpFieldError ewp_detection_swerling_case_error(EwpDetectionRef ref) { return to_c(cast<DetectionWrapper>(ref)->presenter.swerling_case_error()); }
EwpFieldError ewp_detection_beamwidth_error(EwpDetectionRef ref)     { return to_c(cast<DetectionWrapper>(ref)->presenter.beamwidth_error()); }
EwpFieldError ewp_detection_scan_rate_error(EwpDetectionRef ref)     { return to_c(cast<DetectionWrapper>(ref)->presenter.scan_rate_error()); }
EwpFieldError ewp_detection_prf_error(EwpDetectionRef ref)           { return to_c(cast<DetectionWrapper>(ref)->presenter.prf_error()); }
EwpFieldError ewp_detection_bandwidth_error(EwpDetectionRef ref)     { return to_c(cast<DetectionWrapper>(ref)->presenter.bandwidth_error()); }

EwpFieldError ewp_doppler_frequency_error(EwpDopplerRef ref)    { return to_c(cast<DopplerWrapper>(ref)->presenter.frequency_error()); }
EwpFieldError ewp_doppler_radial_speed_error(EwpDopplerRef ref) { return to_c(cast<DopplerWrapper>(ref)->presenter.radial_speed_error()); }
EwpFieldError ewp_doppler_prf_error(EwpDopplerRef ref)          { return to_c(cast<DopplerWrapper>(ref)->presenter.prf_error()); }
EwpFieldError ewp_doppler_bandwidth_error(EwpDopplerRef ref)    { return to_c(cast<DopplerWrapper>(ref)->presenter.bandwidth_error()); }
EwpFieldError ewp_doppler_target_range_error(EwpDopplerRef ref) { return to_c(cast<DopplerWrapper>(ref)->presenter.target_range_error()); }
EwpFieldError ewp_doppler_beamwidth_az_error(EwpDopplerRef ref) { return to_c(cast<DopplerWrapper>(ref)->presenter.beamwidth_az_error()); }
EwpFieldError ewp_doppler_beamwidth_el_error(EwpDopplerRef ref) { return to_c(cast<DopplerWrapper>(ref)->presenter.beamwidth_el_error()); }
// Digital
EwpFieldError ewp_digital_snr_error(EwpDigitalRef ref)                 { return to_c(cast<DigitalWrapper>(ref)->presenter.snr_error()); }
EwpFieldError ewp_digital_bandwidth_error(EwpDigitalRef ref)           { return to_c(cast<DigitalWrapper>(ref)->presenter.bandwidth_error()); }
EwpFieldError ewp_digital_data_rate_error(EwpDigitalRef ref)           { return to_c(cast<DigitalWrapper>(ref)->presenter.data_rate_error()); }
EwpFieldError ewp_digital_chip_rate_error(EwpDigitalRef ref)           { return to_c(cast<DigitalWrapper>(ref)->presenter.chip_rate_error()); }
EwpFieldError ewp_digital_required_eb_no_error(EwpDigitalRef ref)      { return to_c(cast<DigitalWrapper>(ref)->presenter.required_eb_no_error()); }
EwpFieldError ewp_digital_implementation_loss_error(EwpDigitalRef ref) { return to_c(cast<DigitalWrapper>(ref)->presenter.implementation_loss_error()); }
// Antenna
EwpFieldError ewp_antenna_gain_error(EwpAntennaRef ref)         { return to_c(cast<AntennaWrapper>(ref)->presenter.gain_error()); }
EwpFieldError ewp_antenna_az_beamwidth_error(EwpAntennaRef ref) { return to_c(cast<AntennaWrapper>(ref)->presenter.az_beamwidth_error()); }
EwpFieldError ewp_antenna_el_beamwidth_error(EwpAntennaRef ref) { return to_c(cast<AntennaWrapper>(ref)->presenter.el_beamwidth_error()); }
EwpFieldError ewp_antenna_tx_power_error(EwpAntennaRef ref)     { return to_c(cast<AntennaWrapper>(ref)->presenter.tx_power_error()); }
EwpFieldError ewp_antenna_frequency_error(EwpAntennaRef ref)    { return to_c(cast<AntennaWrapper>(ref)->presenter.frequency_error()); }

// ============================================================================
// Reference library (#73)
// ============================================================================
// Bounds-checked lookups into ewpresenter::refdata's static tables; helper
// functions live outside extern "C" (see below) and return nullptr for any
// out-of-range index so Swift optional-binding maps directly onto them.

size_t ewp_ref_page_count(void) { return ewp_ref::page_count(); }
const char* ewp_ref_page_id(size_t page) {
    const auto* p = ewp_ref::page(page);
    return p ? p->id : nullptr;
}
const char* ewp_ref_page_title(size_t page) {
    const auto* p = ewp_ref::page(page);
    return p ? p->title : nullptr;
}
const char* ewp_ref_page_subtitle(size_t page) {
    const auto* p = ewp_ref::page(page);
    return p ? p->subtitle : nullptr;
}
size_t ewp_ref_section_count(size_t page) {
    const auto* p = ewp_ref::page(page);
    return p ? p->section_count : 0;
}
const char* ewp_ref_section_title(size_t page, size_t section) {
    const auto* s = ewp_ref::section(page, section);
    return s ? s->title : nullptr;
}
const char* ewp_ref_section_diagram(size_t page, size_t section) {
    const auto* s = ewp_ref::section(page, section);
    return s ? s->diagram : nullptr;
}
size_t ewp_ref_row_count(size_t page, size_t section) {
    const auto* s = ewp_ref::section(page, section);
    return s ? s->row_count : 0;
}
EwpRefRowKind ewp_ref_row_kind(size_t page, size_t section, size_t row) {
    const auto* r = ewp_ref::row(page, section, row);
    return (r && r->kind == ewpresenter::refdata::RowKind::Formula)
        ? EWP_REF_ROW_FORMULA : EWP_REF_ROW_VALUE;
}
const char* ewp_ref_row_label(size_t page, size_t section, size_t row) {
    const auto* r = ewp_ref::row(page, section, row);
    return r ? r->label : nullptr;
}
const char* ewp_ref_row_value(size_t page, size_t section, size_t row) {
    const auto* r = ewp_ref::row(page, section, row);
    return r ? r->value : nullptr;
}
const char* ewp_ref_row_copy_value(size_t page, size_t section, size_t row) {
    const auto* r = ewp_ref::row(page, section, row);
    return r ? r->copy_value : nullptr;
}
const char* ewp_ref_row_log_value(size_t page, size_t section, size_t row) {
    const auto* r = ewp_ref::row(page, section, row);
    return r ? r->log_value : nullptr;
}
const char* ewp_ref_row_svg_base(size_t page, size_t section, size_t row) {
    const auto* r = ewp_ref::row(page, section, row);
    return r ? r->svg_base : nullptr;
}

} // extern "C"
