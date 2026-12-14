// ReceiverView.swift
import SwiftUI

struct ReceiverView: View {
    @ObservedObject var adapter: ReceiverAdapter

    @State private var bandwidth:   Double
    @State private var noiseFigure: Double
    @State private var requiredSnr: Double
    @State private var iip2:        Double
    @State private var iip3:        Double
    @State private var adcBits:     Int
    // Local copy of the stage array; synced to the adapter on every edit.
    @State private var stages:      [EwpStageInput]

    init(adapter: ReceiverAdapter) {
        self.adapter = adapter
        _bandwidth   = State(initialValue: adapter.defaultBandwidth)
        _noiseFigure = State(initialValue: adapter.defaultNoiseFigure)
        _requiredSnr = State(initialValue: adapter.defaultRequiredSnr)
        _iip2        = State(initialValue: adapter.defaultSecondOrder)
        _iip3        = State(initialValue: adapter.defaultThirdOrder)
        _adcBits     = State(initialValue: adapter.defaultAdcBits)
        _stages      = State(initialValue: adapter.defaultStages)
    }

    private var resultsForCopy: [(label: String, value: String)] {
        [
            ("Sensitivity",      cStr(adapter.output.sensitivity_str)),
            ("Cascaded NF",      cStr(adapter.output.cascaded_nf_str)),
            ("Sys. noise temp",  cStr(adapter.output.system_noise_temp_str)),
            ("Sys. NF equiv.",   cStr(adapter.output.system_nf_str)),
            ("SFDR (2nd order)", cStr(adapter.output.sfdr2_str)),
            ("SFDR (3rd order)", cStr(adapter.output.sfdr3_str)),
            ("Digital DR",       cStr(adapter.output.digital_dr_str)),
            ("SQNR",             cStr(adapter.output.digital_sqnr_str))
        ]
    }

    var body: some View {
        Form {
            Section("System Inputs") {
                InputRow("Bandwidth", unit: "MHz", value: $bandwidth,
                         in: 0.001...10000, step: 0.1, decimals: 3,
                         error: adapter.bandwidthError,
                         help: "IF noise bandwidth — wider bandwidth raises the noise floor and degrades sensitivity") { adapter.setBandwidth($0) }
                InputRow("Noise figure", unit: "dB", value: $noiseFigure,
                         in: 0...30, step: 0.5,
                         error: adapter.noiseFigureError,
                         help: "System noise figure — NF = 0 dB is ideal (noiseless); each additional dB raises the sensitivity floor") { adapter.setNoiseFigure($0) }
                InputRow("Required SNR", unit: "dB", value: $requiredSnr,
                         in: -20...50, step: 0.5,
                         error: adapter.requiredSnrError,
                         help: "Minimum pre-detection SNR for acceptable output — depends on modulation and required BER") { adapter.setRequiredSnr($0) }
                InputRow("IIP2", unit: "dBm", value: $iip2,
                         in: -50...100,
                         error: adapter.secondOrderError,
                         help: "Second-order input intercept point — sets the 2nd-order intermodulation floor") { adapter.setSecondOrderIp($0) }
                InputRow("IIP3", unit: "dBm", value: $iip3,
                         in: -50...100,
                         error: adapter.thirdOrderError,
                         help: "Third-order input intercept point — sets the 3rd-order intermodulation floor; typically the tighter limit") { adapter.setThirdOrderIp($0) }
                LabeledContent("ADC bits") {
                    HStack(spacing: 4) {
                        TextField("", value: $adcBits, format: .number)
                            .frame(width: 100)
                            .textFieldStyle(.roundedBorder)
                            .multilineTextAlignment(.trailing)
                            .overlay(
                                RoundedRectangle(cornerRadius: 5)
                                    .stroke(adapter.adcBitsError.isError ? Color.red : Color.clear, lineWidth: 1.5)
                            )
                            .accessibilityLabel("ADC bits")
                            .accessibilityValue("\(adcBits)")
                        Stepper("", value: $adcBits, in: 1...64)
                            .labelsHidden()
                            .accessibilityLabel("ADC bits stepper")
                        // Blank spacer matching the unit label width in InputRow
                        Spacer().frame(width: 38)
                    }
                }
                .help(adapter.adcBitsError.isError ? adapter.adcBitsError.message
                                                   : "Number of ADC quantisation bits — more bits raise the digital dynamic range and SQNR")
                .onChange(of: adcBits) { adapter.setAdcBits($0) }
            }
            Section("Noise Chain Stages") {
                ForEach(stages.indices, id: \.self) { i in
                    // Pass a Binding into the parent stages array so StageRow
                    // never holds local @State copies — removes stale-value bug
                    // after stage removal (SW-1).
                    StageRow(index: i, stage: $stages[i], error: adapter.stageNfError) { updated in
                        stages[i] = updated
                        adapter.setStages(stages)
                    } onRemove: {
                        guard stages.count > 1 else { return }
                        stages.remove(at: i)
                        adapter.setStages(stages)
                    }
                }
                Button("+ Add stage") {
                    stages.append(EwpStageInput(noise_figure_db: 3.0, gain_db: 0.0))
                    adapter.setStages(stages)
                }
                .buttonStyle(.borderless)
                .disabled(stages.count >= Int(EWP_RECEIVER_MAX_STAGES))
                .accessibilityLabel("Add noise chain stage")
            }
            Section("Results") {
                ResultRow("Sensitivity",      cStr(adapter.output.sensitivity_str),
                          help: "Minimum detectable signal: −114 + 10·log₁₀(BW) + NF + SNR (dBm)")
                ResultRow("Cascaded NF",      cStr(adapter.output.cascaded_nf_str),
                          help: "System noise figure from the Friis formula across the stage chain — front-end stage dominates")
                ResultRow("Sys. noise temp",  cStr(adapter.output.system_noise_temp_str),
                          help: "Equivalent noise temperature: Tₑ = (NFₗᵢₙ − 1) × 290 K")
                ResultRow("Sys. NF equiv.",    cStr(adapter.output.system_nf_str),
                          help: "System NF re-derived from system noise temperature — confirms the round-trip conversion")
                ResultRow("SFDR (2nd order)", cStr(adapter.output.sfdr2_str),
                          help: "2nd-order spurious-free dynamic range: ½ × (IIP2 − sensitivity)")
                ResultRow("SFDR (3rd order)", cStr(adapter.output.sfdr3_str),
                          help: "3rd-order spurious-free dynamic range: ⅔ × (IIP3 − sensitivity) — usually the binding constraint")
                ResultRow("Digital DR",       cStr(adapter.output.digital_dr_str),
                          help: "ADC full-scale-to-LSB level ratio: 20·log₁₀(2ᴺ) ≈ 6.02·N dB")
                ResultRow("SQNR",             cStr(adapter.output.digital_sqnr_str),
                          help: "Quantisation SNR of a full-scale sine: 6.02·N + 1.76 dB — the DR plus the sine's 1.76 dB")
            }
            DiagramSection(names: ["receiver-cascade"])
        }
        .formStyle(.grouped)
        .navigationTitle("Receiver")
        .toolbar {
            ToolbarItem(placement: .primaryAction) {
                CopyResultsButton(rows: resultsForCopy)
            }
        }
    }
}

// ── Stage row ─────────────────────────────────────────────────────────────────

// SW-1 fix: StageRow receives a Binding into the parent stages array rather than
// local @State copies, so it always reflects the parent's truth and cannot hold
// stale values after a stage is removed.
private struct StageRow: View {
    let index:    Int
    @Binding var stage: EwpStageInput
    /// Aggregate stage-chain NF validation error from the bridge (one value
    /// for the whole chain, not per-stage — see ReceiverAdapter.stageNfError).
    let error:    EwpFieldError
    let onChange: (EwpStageInput) -> Void
    let onRemove: () -> Void

    var body: some View {
        HStack(spacing: 6) {
            // NF group — fixed layout, left-aligned
            HStack(spacing: 4) {
                Text("S\(index + 1)")
                    .frame(width: 26, alignment: .leading)
                    .foregroundStyle(.secondary)
                Text("NF").foregroundStyle(.secondary)
                TextField("", value: $stage.noise_figure_db, format: .number.precision(.fractionLength(1)))
                    .multilineTextAlignment(.trailing)
                    .textFieldStyle(.roundedBorder)
                    .frame(width: 68)
                    .overlay(
                        RoundedRectangle(cornerRadius: 5)
                            .stroke(error.isError ? Color.red : Color.clear, lineWidth: 1.5)
                    )
                    .accessibilityLabel("Stage \(index + 1) noise figure")
                    .accessibilityValue("\(stage.noise_figure_db) dB")
                Stepper("", value: $stage.noise_figure_db, in: 0...30, step: 0.5).labelsHidden()
                    .accessibilityLabel("Stage \(index + 1) noise figure stepper")
                Text("dB").foregroundStyle(.secondary).frame(width: 22).accessibilityHidden(true)
            }

            Spacer()

            // G group — fixed layout, right-aligned; isolated so Spacer
            // cannot affect the width of the G TextField.
            HStack(spacing: 4) {
                Text("G").foregroundStyle(.secondary)
                TextField("", value: $stage.gain_db, format: .number.precision(.fractionLength(1)))
                    .multilineTextAlignment(.trailing)
                    .textFieldStyle(.roundedBorder)
                    .frame(width: 68)
                    .accessibilityLabel("Stage \(index + 1) gain")
                    .accessibilityValue("\(stage.gain_db) dB")
                Stepper("", value: $stage.gain_db, in: -60...60, step: 0.5).labelsHidden()
                    .accessibilityLabel("Stage \(index + 1) gain stepper")
                Text("dB").foregroundStyle(.secondary).frame(width: 22).accessibilityHidden(true)
                Button(action: onRemove) {
                    Image(systemName: "minus.circle")
                }
                .buttonStyle(.borderless)
                .foregroundStyle(.red)
                .accessibilityLabel("Remove stage \(index + 1)")
            }
        }
        .help(error.isError ? error.message : "")
        .onChange(of: stage.noise_figure_db) { _ in onChange(stage) }
        .onChange(of: stage.gain_db) { _ in onChange(stage) }
    }
}
