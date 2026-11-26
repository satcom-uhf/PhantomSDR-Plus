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
        name: 'Satcom 245',
        min: -30,
        max: 110,
        initFreq: '245000000', // Частота, на которую встанет VFO при клике на кнопку
        publishBand: '2',      // '1' — показать кнопку в селекторе
        startFreq: 240000000,  // 240 МГц
        endFreq: 250000000,    // 250 МГц
        stepi: 5000,           // Шаг перестройки колесиком/стрелками (5 кГц)
        color: 'rgba(50, 168, 72, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 240000000, endFreq: 250000000 }]
    },
    {
        ITU: 123,
        name: 'Satcom 255',
        min: -30,
        max: 110,
        initFreq: '255000000', // Центр 255 МГц
        publishBand: '2',
        startFreq: 250000000,  // 255 - 5 МГц
        endFreq: 260000000,    // 255 + 5 МГц
        stepi: 5000,
        color: 'rgba(19, 106, 236, 0.6)',
        modes: [{ mode: MODES.FM, startFreq: 250000000, endFreq: 260000000 }]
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
