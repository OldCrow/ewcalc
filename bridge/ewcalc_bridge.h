#pragma once
/// @file ewcalc_bridge.h
/// @brief C bridge between ewpresenter (C++20) and Swift.
///
/// Exposes a plain-C API: opaque handles, value-type output structs with
/// fixed-size string fields, and C function-pointer callbacks.  Swift can
/// import this header directly via a bridging header; no Obj-C++ required.

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Maximum length of any formatted result string (including null terminator).
#define EWP_STR_MAX 80

/// Validation status for a single input field.
/// Numeric values match ewpresenter::FieldError exactly.
typedef enum {
    EWP_FIELD_OK               = 0, ///< Value is valid.
    EWP_FIELD_BELOW_MINIMUM    = 1, ///< Value is below the minimum for this field.
    EWP_FIELD_ABOVE_MAXIMUM    = 2, ///< Value exceeds the maximum for this field.
    EWP_FIELD_INVALID_ZERO     = 3, ///< Value is zero where it must be strictly positive.
    EWP_FIELD_INVALID_NEGATIVE = 4, ///< Value is negative where it must be non-negative.
    EWP_FIELD_NOT_FINITE       = 5  ///< Value is NaN or infinite.
} EwpFieldError;

// ============================================================================
// Propagation
// ============================================================================

typedef struct EwpPropagationOutput {
    char fspl_str[EWP_STR_MAX];
    char two_ray_loss_str[EWP_STR_MAX];
    char fresnel_zone_str[EWP_STR_MAX];
    char path_loss_str[EWP_STR_MAX];
    char regime_str[EWP_STR_MAX];
    char earth_bulge_str[EWP_STR_MAX];
    char horizon_range_str[EWP_STR_MAX];
    char diffraction_loss_str[EWP_STR_MAX];
    bool valid;
} EwpPropagationOutput;

typedef void* EwpPropagationRef;
typedef void (*EwpPropagationCallback)(EwpPropagationOutput output, void* ctx);

EwpPropagationRef ewp_propagation_create(void);
void              ewp_propagation_destroy(EwpPropagationRef ref);

void ewp_propagation_set_distance(EwpPropagationRef ref, double km);
void ewp_propagation_set_frequency(EwpPropagationRef ref, double mhz);
void ewp_propagation_set_tx_height(EwpPropagationRef ref, double m);
void ewp_propagation_set_rx_height(EwpPropagationRef ref, double m);
void ewp_propagation_set_obstruction_height(EwpPropagationRef ref, double m);
void ewp_propagation_set_callback(EwpPropagationRef ref, EwpPropagationCallback cb, void* ctx);

double               ewp_propagation_distance(EwpPropagationRef ref);
double               ewp_propagation_frequency(EwpPropagationRef ref);
double               ewp_propagation_tx_height(EwpPropagationRef ref);
double               ewp_propagation_rx_height(EwpPropagationRef ref);
double               ewp_propagation_obstruction_height(EwpPropagationRef ref);
EwpFieldError ewp_propagation_distance_error(EwpPropagationRef ref);
EwpFieldError ewp_propagation_frequency_error(EwpPropagationRef ref);
EwpFieldError ewp_propagation_tx_height_error(EwpPropagationRef ref);
EwpFieldError ewp_propagation_rx_height_error(EwpPropagationRef ref);
EwpFieldError ewp_propagation_obstruction_height_error(EwpPropagationRef ref);
EwpPropagationOutput ewp_propagation_output(EwpPropagationRef ref);

// ============================================================================
// Link Budget
// ============================================================================

typedef struct EwpLinkOutput {
    char received_power_str[EWP_STR_MAX];
    char path_loss_str[EWP_STR_MAX];
    char fresnel_zone_str[EWP_STR_MAX];
    char regime_str[EWP_STR_MAX];
    char link_margin_str[EWP_STR_MAX];
    char effective_range_str[EWP_STR_MAX];
    char range_regime_str[EWP_STR_MAX];
    bool valid;
} EwpLinkOutput;

typedef void* EwpLinkRef;
typedef void (*EwpLinkCallback)(EwpLinkOutput output, void* ctx);

EwpLinkRef ewp_link_create(void);
void       ewp_link_destroy(EwpLinkRef ref);

void ewp_link_set_tx_power(EwpLinkRef ref, double dbm);
void ewp_link_set_tx_gain(EwpLinkRef ref, double db);
void ewp_link_set_rx_gain(EwpLinkRef ref, double db);
void ewp_link_set_distance(EwpLinkRef ref, double km);
void ewp_link_set_tx_height(EwpLinkRef ref, double m);
void ewp_link_set_rx_height(EwpLinkRef ref, double m);
void ewp_link_set_frequency(EwpLinkRef ref, double mhz);
void ewp_link_set_rx_sensitivity(EwpLinkRef ref, double dbm);
void ewp_link_set_callback(EwpLinkRef ref, EwpLinkCallback cb, void* ctx);

double      ewp_link_tx_power(EwpLinkRef ref);
double      ewp_link_tx_gain(EwpLinkRef ref);
double      ewp_link_rx_gain(EwpLinkRef ref);
double      ewp_link_distance(EwpLinkRef ref);
double      ewp_link_tx_height(EwpLinkRef ref);
double      ewp_link_rx_height(EwpLinkRef ref);
double      ewp_link_frequency(EwpLinkRef ref);
double      ewp_link_rx_sensitivity(EwpLinkRef ref);
EwpFieldError ewp_link_tx_power_error(EwpLinkRef ref);
EwpFieldError ewp_link_tx_gain_error(EwpLinkRef ref);
EwpFieldError ewp_link_rx_gain_error(EwpLinkRef ref);
EwpFieldError ewp_link_distance_error(EwpLinkRef ref);
EwpFieldError ewp_link_tx_height_error(EwpLinkRef ref);
EwpFieldError ewp_link_rx_height_error(EwpLinkRef ref);
EwpFieldError ewp_link_frequency_error(EwpLinkRef ref);
EwpFieldError ewp_link_rx_sensitivity_error(EwpLinkRef ref);
EwpLinkOutput ewp_link_output(EwpLinkRef ref);

// ============================================================================
// Receiver
// ============================================================================

typedef struct EwpStageInput {
    double noise_figure_db;
    double gain_db;
} EwpStageInput;

typedef struct EwpReceiverOutput {
    char sensitivity_str[EWP_STR_MAX];
    char cascaded_nf_str[EWP_STR_MAX];
    char sfdr2_str[EWP_STR_MAX];
    char sfdr3_str[EWP_STR_MAX];
    char digital_dr_str[EWP_STR_MAX];
    char digital_sqnr_str[EWP_STR_MAX];
    char system_noise_temp_str[EWP_STR_MAX];
    char system_nf_str[EWP_STR_MAX];
    bool valid;
} EwpReceiverOutput;

typedef void* EwpReceiverRef;
typedef void (*EwpReceiverCallback)(EwpReceiverOutput output, void* ctx);

EwpReceiverRef ewp_receiver_create(void);
void           ewp_receiver_destroy(EwpReceiverRef ref);

void ewp_receiver_set_bandwidth(EwpReceiverRef ref, double mhz);
void ewp_receiver_set_noise_figure(EwpReceiverRef ref, double db);
void ewp_receiver_set_required_snr(EwpReceiverRef ref, double db);
void ewp_receiver_set_second_order_ip(EwpReceiverRef ref, double dbm);
void ewp_receiver_set_third_order_ip(EwpReceiverRef ref, double dbm);
void ewp_receiver_set_adc_bits(EwpReceiverRef ref, int bits);
/// Most stages the receiver chain holds (ReceiverPresenter::kMaxStages).
#define EWP_RECEIVER_MAX_STAGES 32
/// Replace the full stage chain. `stages` must remain valid only for the
/// duration of this call; the bridge copies the data. Entries past
/// EWP_RECEIVER_MAX_STAGES are ignored.
void ewp_receiver_set_stages(EwpReceiverRef ref, const EwpStageInput* stages, int count);
void ewp_receiver_set_callback(EwpReceiverRef ref, EwpReceiverCallback cb, void* ctx);

double         ewp_receiver_bandwidth(EwpReceiverRef ref);
double         ewp_receiver_noise_figure(EwpReceiverRef ref);
double         ewp_receiver_required_snr(EwpReceiverRef ref);
double         ewp_receiver_second_order_ip(EwpReceiverRef ref);
double         ewp_receiver_third_order_ip(EwpReceiverRef ref);
int            ewp_receiver_adc_bits(EwpReceiverRef ref);
int            ewp_receiver_stage_count(EwpReceiverRef ref);
EwpStageInput  ewp_receiver_stage(EwpReceiverRef ref, int index);
EwpFieldError ewp_receiver_bandwidth_error(EwpReceiverRef ref);
EwpFieldError ewp_receiver_noise_figure_error(EwpReceiverRef ref);
EwpFieldError ewp_receiver_required_snr_error(EwpReceiverRef ref);
EwpFieldError ewp_receiver_second_order_ip_error(EwpReceiverRef ref);
EwpFieldError ewp_receiver_third_order_ip_error(EwpReceiverRef ref);
EwpFieldError ewp_receiver_adc_bits_error(EwpReceiverRef ref);
EwpFieldError ewp_receiver_stage_nf_error(EwpReceiverRef ref);
EwpReceiverOutput ewp_receiver_output(EwpReceiverRef ref);

// ============================================================================
// Jamming
// ============================================================================

typedef struct EwpJammingOutput {
    char js_ratio_str[EWP_STR_MAX];
    char signal_at_rx_str[EWP_STR_MAX];
    char jammer_at_rx_str[EWP_STR_MAX];
    char optimum_bw_str[EWP_STR_MAX];
    char duty_cycle_str[EWP_STR_MAX];
    char burnthrough_range_str[EWP_STR_MAX];
    bool valid;
} EwpJammingOutput;

typedef void* EwpJammingRef;
typedef void (*EwpJammingCallback)(EwpJammingOutput output, void* ctx);

EwpJammingRef ewp_jamming_create(void);
void          ewp_jamming_destroy(EwpJammingRef ref);

void ewp_jamming_set_signal_erp(EwpJammingRef ref, double dbm);
void ewp_jamming_set_jammer_erp(EwpJammingRef ref, double dbm);
void ewp_jamming_set_signal_dist(EwpJammingRef ref, double km);
void ewp_jamming_set_jammer_dist(EwpJammingRef ref, double km);
void ewp_jamming_set_signal_height(EwpJammingRef ref, double m);
void ewp_jamming_set_jammer_height(EwpJammingRef ref, double m);
void ewp_jamming_set_rx_height(EwpJammingRef ref, double m);
void ewp_jamming_set_frequency(EwpJammingRef ref, double mhz);
void ewp_jamming_set_rx_gain_signal(EwpJammingRef ref, double db);
void ewp_jamming_set_rx_gain_jammer(EwpJammingRef ref, double db);
void ewp_jamming_set_signal_bandwidth(EwpJammingRef ref, double mhz);
void ewp_jamming_set_hop_range(EwpJammingRef ref, double mhz);
void ewp_jamming_set_js_threshold(EwpJammingRef ref, double db);
void ewp_jamming_set_callback(EwpJammingRef ref, EwpJammingCallback cb, void* ctx);

double        ewp_jamming_signal_erp(EwpJammingRef ref);
double        ewp_jamming_jammer_erp(EwpJammingRef ref);
double        ewp_jamming_signal_dist(EwpJammingRef ref);
double        ewp_jamming_jammer_dist(EwpJammingRef ref);
double        ewp_jamming_signal_height(EwpJammingRef ref);
double        ewp_jamming_jammer_height(EwpJammingRef ref);
double        ewp_jamming_rx_height(EwpJammingRef ref);
double        ewp_jamming_frequency(EwpJammingRef ref);
double        ewp_jamming_rx_gain_signal(EwpJammingRef ref);
double        ewp_jamming_rx_gain_jammer(EwpJammingRef ref);
double        ewp_jamming_signal_bandwidth(EwpJammingRef ref);
double        ewp_jamming_hop_range(EwpJammingRef ref);
double        ewp_jamming_js_threshold(EwpJammingRef ref);
EwpFieldError ewp_jamming_signal_erp_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_jammer_erp_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_signal_dist_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_jammer_dist_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_signal_height_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_jammer_height_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_rx_height_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_frequency_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_rx_gain_signal_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_rx_gain_jammer_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_signal_bandwidth_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_hop_range_error(EwpJammingRef ref);
EwpFieldError ewp_jamming_js_threshold_error(EwpJammingRef ref);
EwpJammingOutput ewp_jamming_output(EwpJammingRef ref);

// ============================================================================
// Location
// ============================================================================

typedef struct EwpLocationOutput {
    char cep_aoa_str[EWP_STR_MAX];
    char cep_tdoa_str[EWP_STR_MAX];
    char cep_eep_str[EWP_STR_MAX];
    bool valid;
} EwpLocationOutput;

typedef void* EwpLocationRef;
typedef void (*EwpLocationCallback)(EwpLocationOutput output, void* ctx);

EwpLocationRef ewp_location_create(void);
void           ewp_location_destroy(EwpLocationRef ref);

void ewp_location_set_rms_bearing_error(EwpLocationRef ref, double deg);
void ewp_location_set_aoa_range(EwpLocationRef ref, double km);
void ewp_location_set_rms_time_error(EwpLocationRef ref, double ns);
void ewp_location_set_baseline(EwpLocationRef ref, double km);
void ewp_location_set_semi_major(EwpLocationRef ref, double km);
void ewp_location_set_semi_minor(EwpLocationRef ref, double km);
void ewp_location_set_callback(EwpLocationRef ref, EwpLocationCallback cb, void* ctx);

double         ewp_location_rms_bearing_error(EwpLocationRef ref);
double         ewp_location_aoa_range(EwpLocationRef ref);
double         ewp_location_rms_time_error(EwpLocationRef ref);
double         ewp_location_baseline(EwpLocationRef ref);
double         ewp_location_semi_major(EwpLocationRef ref);
double         ewp_location_semi_minor(EwpLocationRef ref);
// Note: rms_bearing_error and rms_time_error name the physical quantity (degrees/ns);
// _field_error suffix distinguishes the validation-status accessors.
EwpFieldError ewp_location_rms_bearing_field_error(EwpLocationRef ref);
EwpFieldError ewp_location_aoa_range_error(EwpLocationRef ref);
EwpFieldError ewp_location_rms_time_field_error(EwpLocationRef ref);
EwpFieldError ewp_location_baseline_error(EwpLocationRef ref);
EwpFieldError ewp_location_semi_major_error(EwpLocationRef ref);
EwpFieldError ewp_location_semi_minor_error(EwpLocationRef ref);
/// Set to EWP_FIELD_ABOVE_MAXIMUM when semi_minor > semi_major; EWP_FIELD_OK otherwise.
EwpFieldError ewp_location_eep_axis_error(EwpLocationRef ref);
EwpLocationOutput ewp_location_output(EwpLocationRef ref);

// ============================================================================
// Radar
// ============================================================================

typedef struct EwpRadarOutput {
    char max_range_str[EWP_STR_MAX];
    char two_way_loss_str[EWP_STR_MAX];
    char pulse_compression_gain_str[EWP_STR_MAX];
    char coherent_integration_gain_str[EWP_STR_MAX];
    char lpi_advantage_str[EWP_STR_MAX];
    char target_rcs_str[EWP_STR_MAX];
    bool valid;
} EwpRadarOutput;

typedef void* EwpRadarRef;
typedef void (*EwpRadarCallback)(EwpRadarOutput output, void* ctx);

EwpRadarRef ewp_radar_create(void);
void        ewp_radar_destroy(EwpRadarRef ref);

void ewp_radar_set_tx_power(EwpRadarRef ref, double dbm);
void ewp_radar_set_antenna_gain(EwpRadarRef ref, double dbi);
void ewp_radar_set_target_rcs(EwpRadarRef ref, double dbsm);
void ewp_radar_set_frequency(EwpRadarRef ref, double mhz);
void ewp_radar_set_system_losses(EwpRadarRef ref, double db);
void ewp_radar_set_noise_figure(EwpRadarRef ref, double db);
void ewp_radar_set_bandwidth(EwpRadarRef ref, double mhz);
void ewp_radar_set_required_snr(EwpRadarRef ref, double db);
void ewp_radar_set_time_bandwidth(EwpRadarRef ref, double tb);
void ewp_radar_set_num_pulses(EwpRadarRef ref, int n);
void ewp_radar_set_callback(EwpRadarRef ref, EwpRadarCallback cb, void* ctx);

double        ewp_radar_tx_power(EwpRadarRef ref);
double        ewp_radar_antenna_gain(EwpRadarRef ref);
double        ewp_radar_target_rcs(EwpRadarRef ref);
double        ewp_radar_frequency(EwpRadarRef ref);
double        ewp_radar_system_losses(EwpRadarRef ref);
double        ewp_radar_noise_figure(EwpRadarRef ref);
double        ewp_radar_bandwidth(EwpRadarRef ref);
double        ewp_radar_required_snr(EwpRadarRef ref);
double        ewp_radar_time_bandwidth(EwpRadarRef ref);
int           ewp_radar_num_pulses(EwpRadarRef ref);
EwpFieldError ewp_radar_tx_power_error(EwpRadarRef ref);
EwpFieldError ewp_radar_antenna_gain_error(EwpRadarRef ref);
EwpFieldError ewp_radar_target_rcs_error(EwpRadarRef ref);
EwpFieldError ewp_radar_frequency_error(EwpRadarRef ref);
EwpFieldError ewp_radar_system_losses_error(EwpRadarRef ref);
EwpFieldError ewp_radar_noise_figure_error(EwpRadarRef ref);
EwpFieldError ewp_radar_bandwidth_error(EwpRadarRef ref);
EwpFieldError ewp_radar_required_snr_error(EwpRadarRef ref);
EwpFieldError ewp_radar_time_bandwidth_error(EwpRadarRef ref);
EwpFieldError ewp_radar_num_pulses_error(EwpRadarRef ref);
EwpRadarOutput ewp_radar_output(EwpRadarRef ref);

// ============================================================================
// Detection
// ============================================================================

typedef struct EwpDetectionOutput {
    char required_snr_str[EWP_STR_MAX];
    char required_snr_albersheim_str[EWP_STR_MAX];
    char fluctuation_loss_str[EWP_STR_MAX];
    char dwell_time_str[EWP_STR_MAX];
    char hits_per_scan_str[EWP_STR_MAX];
    char far_str[EWP_STR_MAX];
    bool valid;
} EwpDetectionOutput;

typedef void* EwpDetectionRef;
typedef void (*EwpDetectionCallback)(EwpDetectionOutput output, void* ctx);

EwpDetectionRef ewp_detection_create(void);
void            ewp_detection_destroy(EwpDetectionRef ref);

void ewp_detection_set_pd(EwpDetectionRef ref, double pd);
void ewp_detection_set_pfa_exponent(EwpDetectionRef ref, double x);
void ewp_detection_set_num_pulses(EwpDetectionRef ref, int n);
void ewp_detection_set_swerling_case(EwpDetectionRef ref, int c);
void ewp_detection_set_beamwidth(EwpDetectionRef ref, double deg);
void ewp_detection_set_scan_rate(EwpDetectionRef ref, double deg_s);
void ewp_detection_set_prf(EwpDetectionRef ref, double hz);
void ewp_detection_set_bandwidth(EwpDetectionRef ref, double mhz);
void ewp_detection_set_callback(EwpDetectionRef ref, EwpDetectionCallback cb, void* ctx);

double        ewp_detection_pd(EwpDetectionRef ref);
double        ewp_detection_pfa_exponent(EwpDetectionRef ref);
int           ewp_detection_num_pulses(EwpDetectionRef ref);
int           ewp_detection_swerling_case(EwpDetectionRef ref);
double        ewp_detection_beamwidth(EwpDetectionRef ref);
double        ewp_detection_scan_rate(EwpDetectionRef ref);
double        ewp_detection_prf(EwpDetectionRef ref);
double        ewp_detection_bandwidth(EwpDetectionRef ref);
EwpFieldError ewp_detection_pd_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_pfa_exponent_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_num_pulses_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_swerling_case_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_beamwidth_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_scan_rate_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_prf_error(EwpDetectionRef ref);
EwpFieldError ewp_detection_bandwidth_error(EwpDetectionRef ref);
EwpDetectionOutput ewp_detection_output(EwpDetectionRef ref);

// ============================================================================
// Radar Jamming (self-protection / stand-off)
// ============================================================================

#define EWP_RADAR_JAMMING_SELF_PROTECTION 0
#define EWP_RADAR_JAMMING_STAND_OFF       1

typedef struct EwpRadarJammingOutput {
    char js_ratio_str[EWP_STR_MAX];
    char js_margin_str[EWP_STR_MAX];
    char burnthrough_range_str[EWP_STR_MAX];
    char status_str[EWP_STR_MAX];
    bool jammer_effective;
    bool valid;
} EwpRadarJammingOutput;

typedef void* EwpRadarJammingRef;
typedef void (*EwpRadarJammingCallback)(EwpRadarJammingOutput output, void* ctx);

EwpRadarJammingRef ewp_radar_jamming_create(void);
void               ewp_radar_jamming_destroy(EwpRadarJammingRef ref);

void ewp_radar_jamming_set_geometry(EwpRadarJammingRef ref, int g);
void ewp_radar_jamming_set_radar_erp(EwpRadarJammingRef ref, double dbm);
void ewp_radar_jamming_set_jammer_erp(EwpRadarJammingRef ref, double dbm);
void ewp_radar_jamming_set_target_rcs(EwpRadarJammingRef ref, double dbsm);
void ewp_radar_jamming_set_target_range(EwpRadarJammingRef ref, double km);
void ewp_radar_jamming_set_jammer_range(EwpRadarJammingRef ref, double km);
void ewp_radar_jamming_set_mainbeam_gain(EwpRadarJammingRef ref, double db);
void ewp_radar_jamming_set_sidelobe_gain(EwpRadarJammingRef ref, double db);
void ewp_radar_jamming_set_js_threshold(EwpRadarJammingRef ref, double db);
void ewp_radar_jamming_set_callback(EwpRadarJammingRef ref, EwpRadarJammingCallback cb, void* ctx);

int           ewp_radar_jamming_geometry(EwpRadarJammingRef ref);
double        ewp_radar_jamming_radar_erp(EwpRadarJammingRef ref);
double        ewp_radar_jamming_jammer_erp(EwpRadarJammingRef ref);
double        ewp_radar_jamming_target_rcs(EwpRadarJammingRef ref);
double        ewp_radar_jamming_target_range(EwpRadarJammingRef ref);
double        ewp_radar_jamming_jammer_range(EwpRadarJammingRef ref);
double        ewp_radar_jamming_mainbeam_gain(EwpRadarJammingRef ref);
double        ewp_radar_jamming_sidelobe_gain(EwpRadarJammingRef ref);
double        ewp_radar_jamming_js_threshold(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_geometry_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_radar_erp_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_jammer_erp_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_target_rcs_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_target_range_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_jammer_range_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_mainbeam_gain_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_sidelobe_gain_error(EwpRadarJammingRef ref);
EwpFieldError ewp_radar_jamming_js_threshold_error(EwpRadarJammingRef ref);
EwpRadarJammingOutput ewp_radar_jamming_output(EwpRadarJammingRef ref);

// ============================================================================
// Doppler & Resolution
// ============================================================================

typedef struct EwpDopplerOutput {
    char doppler_shift_str[EWP_STR_MAX];
    char unambiguous_range_str[EWP_STR_MAX];
    char blind_speed_str[EWP_STR_MAX];
    char unambiguous_velocity_str[EWP_STR_MAX];
    char range_resolution_str[EWP_STR_MAX];
    char cross_range_az_str[EWP_STR_MAX];
    char cross_range_el_str[EWP_STR_MAX];
    bool valid;
} EwpDopplerOutput;

typedef void* EwpDopplerRef;
typedef void (*EwpDopplerCallback)(EwpDopplerOutput output, void* ctx);

EwpDopplerRef ewp_doppler_create(void);
void          ewp_doppler_destroy(EwpDopplerRef ref);

void ewp_doppler_set_frequency(EwpDopplerRef ref, double mhz);
void ewp_doppler_set_radial_speed(EwpDopplerRef ref, double m_s);
void ewp_doppler_set_prf(EwpDopplerRef ref, double hz);
void ewp_doppler_set_bandwidth(EwpDopplerRef ref, double mhz);
void ewp_doppler_set_target_range(EwpDopplerRef ref, double km);
void ewp_doppler_set_beamwidth_az(EwpDopplerRef ref, double deg);
void ewp_doppler_set_beamwidth_el(EwpDopplerRef ref, double deg);
void ewp_doppler_set_callback(EwpDopplerRef ref, EwpDopplerCallback cb, void* ctx);

double        ewp_doppler_frequency(EwpDopplerRef ref);
double        ewp_doppler_radial_speed(EwpDopplerRef ref);
double        ewp_doppler_prf(EwpDopplerRef ref);
double        ewp_doppler_bandwidth(EwpDopplerRef ref);
double        ewp_doppler_target_range(EwpDopplerRef ref);
double        ewp_doppler_beamwidth_az(EwpDopplerRef ref);
double        ewp_doppler_beamwidth_el(EwpDopplerRef ref);
EwpFieldError ewp_doppler_frequency_error(EwpDopplerRef ref);
EwpFieldError ewp_doppler_radial_speed_error(EwpDopplerRef ref);
EwpFieldError ewp_doppler_prf_error(EwpDopplerRef ref);
EwpFieldError ewp_doppler_bandwidth_error(EwpDopplerRef ref);
EwpFieldError ewp_doppler_target_range_error(EwpDopplerRef ref);
EwpFieldError ewp_doppler_beamwidth_az_error(EwpDopplerRef ref);
EwpFieldError ewp_doppler_beamwidth_el_error(EwpDopplerRef ref);
EwpDopplerOutput ewp_doppler_output(EwpDopplerRef ref);

// ============================================================================
// Digital / Spread Spectrum
// ============================================================================

typedef struct EwpDigitalOutput {
    char eb_no_str[EWP_STR_MAX];
    char required_snr_for_eb_no_str[EWP_STR_MAX];
    char process_gain_str[EWP_STR_MAX];
    char jamming_margin_str[EWP_STR_MAX];
    char required_js_str[EWP_STR_MAX];
    bool valid;
} EwpDigitalOutput;

typedef void* EwpDigitalRef;
typedef void (*EwpDigitalCallback)(EwpDigitalOutput output, void* ctx);

EwpDigitalRef ewp_digital_create(void);
void          ewp_digital_destroy(EwpDigitalRef ref);

void ewp_digital_set_snr(EwpDigitalRef ref, double db);
void ewp_digital_set_bandwidth(EwpDigitalRef ref, double mhz);
void ewp_digital_set_data_rate(EwpDigitalRef ref, double mbps);
void ewp_digital_set_chip_rate(EwpDigitalRef ref, double mcps);
void ewp_digital_set_required_eb_no(EwpDigitalRef ref, double db);
void ewp_digital_set_implementation_loss(EwpDigitalRef ref, double db);
void ewp_digital_set_callback(EwpDigitalRef ref, EwpDigitalCallback cb, void* ctx);

double           ewp_digital_snr(EwpDigitalRef ref);
double           ewp_digital_bandwidth(EwpDigitalRef ref);
double           ewp_digital_data_rate(EwpDigitalRef ref);
double           ewp_digital_chip_rate(EwpDigitalRef ref);
double           ewp_digital_required_eb_no(EwpDigitalRef ref);
double           ewp_digital_implementation_loss(EwpDigitalRef ref);
EwpFieldError ewp_digital_snr_error(EwpDigitalRef ref);
EwpFieldError ewp_digital_bandwidth_error(EwpDigitalRef ref);
EwpFieldError ewp_digital_data_rate_error(EwpDigitalRef ref);
EwpFieldError ewp_digital_chip_rate_error(EwpDigitalRef ref);
EwpFieldError ewp_digital_required_eb_no_error(EwpDigitalRef ref);
EwpFieldError ewp_digital_implementation_loss_error(EwpDigitalRef ref);
EwpDigitalOutput ewp_digital_output(EwpDigitalRef ref);

// ============================================================================
// Antenna
// ============================================================================
typedef struct EwpAntennaOutput {
    char erp_str[EWP_STR_MAX];
    char beamwidth_from_gain_str[EWP_STR_MAX];
    char gain_from_beamwidth_str[EWP_STR_MAX];
    char wavelength_str[EWP_STR_MAX];
    bool valid;
} EwpAntennaOutput;

typedef void* EwpAntennaRef;
typedef void (*EwpAntennaCallback)(EwpAntennaOutput output, void* ctx);

EwpAntennaRef ewp_antenna_create(void);
void          ewp_antenna_destroy(EwpAntennaRef ref);

void ewp_antenna_set_gain(EwpAntennaRef ref, double dbi);
void ewp_antenna_set_az_beamwidth(EwpAntennaRef ref, double deg);
void ewp_antenna_set_el_beamwidth(EwpAntennaRef ref, double deg);
void ewp_antenna_set_tx_power(EwpAntennaRef ref, double dbm);
void ewp_antenna_set_frequency(EwpAntennaRef ref, double mhz);
void ewp_antenna_set_callback(EwpAntennaRef ref, EwpAntennaCallback cb, void* ctx);

double           ewp_antenna_gain(EwpAntennaRef ref);
double           ewp_antenna_az_beamwidth(EwpAntennaRef ref);
double           ewp_antenna_el_beamwidth(EwpAntennaRef ref);
double           ewp_antenna_tx_power(EwpAntennaRef ref);
double           ewp_antenna_frequency(EwpAntennaRef ref);
EwpFieldError ewp_antenna_gain_error(EwpAntennaRef ref);
EwpFieldError ewp_antenna_az_beamwidth_error(EwpAntennaRef ref);
EwpFieldError ewp_antenna_el_beamwidth_error(EwpAntennaRef ref);
EwpFieldError ewp_antenna_tx_power_error(EwpAntennaRef ref);
EwpFieldError ewp_antenna_frequency_error(EwpAntennaRef ref);
EwpAntennaOutput ewp_antenna_output(EwpAntennaRef ref);

// ============================================================================
// Reference library (#73) — read-only static content, no handles.
// ============================================================================
// Index-based accessors over ewpresenter::refdata. All returned strings are
// pointers to static-lifetime UTF-8 data (never freed by the caller); a NULL
// return means "field not present" or "index out of range". Counts return 0
// for out-of-range parents.

/// Kind of a reference row. Numeric values match refdata::RowKind exactly.
typedef enum {
    EWP_REF_ROW_VALUE   = 0, ///< label + display value (+ optional copy value)
    EWP_REF_ROW_FORMULA = 1  ///< typeset formula with Unicode alt text
} EwpRefRowKind;

size_t      ewp_ref_page_count(void);
const char* ewp_ref_page_id(size_t page);
const char* ewp_ref_page_title(size_t page);
const char* ewp_ref_page_subtitle(size_t page);

size_t      ewp_ref_section_count(size_t page);
const char* ewp_ref_section_title(size_t page, size_t section);
/// Base name of the section's optional geometry thumbnail (a #72 diagram
/// PNG bundled from assets/diagrams/png); NULL when the section has none.
const char* ewp_ref_section_diagram(size_t page, size_t section);

size_t        ewp_ref_row_count(size_t page, size_t section);
EwpRefRowKind ewp_ref_row_kind(size_t page, size_t section, size_t row);
const char*   ewp_ref_row_label(size_t page, size_t section, size_t row);
const char*   ewp_ref_row_value(size_t page, size_t section, size_t row);
/// NULL when the row has no copy button (value rows with range values, and
/// all formula rows — formula copy text is ewp_ref_row_value).
const char*   ewp_ref_row_copy_value(size_t page, size_t section, size_t row);
/// Formula rows: log-form Unicode text, NULL when no log form. Else NULL.
const char*   ewp_ref_row_log_value(size_t page, size_t section, size_t row);
/// Formula rows: base name of the typeset asset pair "<base>-std"/"<base>-log"
/// bundled from assets/formulas/png/. Else NULL.
const char*   ewp_ref_row_svg_base(size_t page, size_t section, size_t row);

#ifdef __cplusplus
}
#endif
