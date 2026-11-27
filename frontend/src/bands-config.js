// Band configuration for radio frequencies
// This file defines all the radio bands with their properties

const MODES = {
    AM: 'AM',
    FM: 'FM',
    LSB: 'LSB',
    USB: 'USB',
    CW: 'CW-U',
    DIGITAL: 'DIGITAL'
};

const bands = [
    {
        ITU: 123,
        name: 'Маркер 248',
        min: -30,
        max: 110,
        initFreq: '248150000',
        publishBand: '2',
        startFreq: 248000000,
        endFreq: 248500000,
        stepi: 5000,
        color: 'rgba(50, 168, 72, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 248000000, endFreq: 248500000 }]
    },
    {
        ITU: 123,
        name: 'Узкие 249',
        min: -30,
        max: 110,
        initFreq: '249325000',
        publishBand: '2',
        startFreq: 248700000,
        endFreq: 249500000,
        stepi: 2500,
        color: 'rgba(224, 92, 40, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 248700000, endFreq: 249500000 }]
    },
    {
        ITU: 123,
        name: '250-252',
        min: -30,
        max: 110,
        initFreq: '252150000',
        publishBand: '2',
        startFreq: 250000000,
        endFreq: 252500000,
        stepi: 5000,
        color: 'rgba(149, 74, 219, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 250000000, endFreq: 252500000 }]
    },
    {
        ITU: 123,
        name: '253-258',
        min: -30,
        max: 110,
        initFreq: '255550000',
        publishBand: '2',
        startFreq: 253000000,
        endFreq: 258000000,
        stepi: 5000,
        color: 'rgba(68, 207, 33, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 253000000, endFreq: 258000000 }]
    },
    {
        ITU: 123,
        name: 'Satcom 265',
        min: -30,
        max: 110,
        initFreq: '265000000',
        publishBand: '2',
        startFreq: 260000000,  // 260 МГц
        endFreq: 270000000,    // 270 МГц
        stepi: 5000,
        color: 'rgba(199, 12, 193, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 260000000, endFreq: 270000000 }]
    }
];

// Не забудьте оставить экспорт в конце файла, если он там был (например, export { bands, MODES }; или export default bands;)


// Export for use in other files
export { bands, MODES };
