var widgets = [
  { label: 'None', value: '0' },
  { label: 'Heart rate', value: '1' },
  { label: 'Steps', value: '2' },
  { label: 'Distance', value: '3' },
  { label: 'Active calories', value: '4' },
  { label: 'Sleep', value: '5' },
  { label: 'Battery', value: '6' },
  { label: 'Phone connection', value: '7' },
  { label: 'Date', value: '8' },
  { label: 'Weather', value: '9' },
  { label: 'Complication 1', value: '10' },
  { label: 'Complication 2', value: '11' },
  { label: 'Complication 3', value: '12' },
  { label: 'Complication 4', value: '13' },
  { label: 'Complication 5', value: '14' }
];

module.exports = [
  { type: 'heading', defaultValue: 'Amazingly Fitting' },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Widgets' },
      { type: 'text', defaultValue: 'Complications 1-5 are the readings you pick in the Pebble app under Settings, Plugins, Complications.' },
      // Only diorite and emery have a heart rate sensor. Keep in sync with DEFAULT_SLOT1 in main.c.
      { type: 'select', messageKey: 'Slot1', label: 'Top widget', defaultValue: '1', options: widgets,
        capabilities: ['NOT_PLATFORM_BASALT', 'NOT_PLATFORM_CHALK', 'NOT_PLATFORM_FLINT', 'NOT_PLATFORM_GABBRO'] },
      { type: 'select', messageKey: 'Slot1', label: 'Top widget', defaultValue: '8', options: widgets,
        capabilities: ['NOT_PLATFORM_DIORITE', 'NOT_PLATFORM_EMERY'] },
      { type: 'color', messageKey: 'Icon1Color', label: 'Top icon color', defaultValue: '0xFF0000', capabilities: ['COLOR'] },
      { type: 'select', messageKey: 'Slot2', label: 'Bottom widget', defaultValue: '2', options: widgets },
      { type: 'color', messageKey: 'Icon2Color', label: 'Bottom icon color', defaultValue: '0x55AAFF', capabilities: ['COLOR'] },
      { type: 'select', messageKey: 'QuickSlot', label: 'Widget during Quick View', defaultValue: '8', options: widgets },
      { type: 'toggle', messageKey: 'Imperial', label: 'Distance in miles', defaultValue: false }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Look' },
      { type: 'toggle', messageKey: 'Light', label: 'Light theme', defaultValue: false },
      { type: 'toggle', messageKey: 'GoalBar', label: 'Step goal progress', defaultValue: false },
      { type: 'color', messageKey: 'AccentColor', label: 'Goal progress color', defaultValue: '0x55AAFF', capabilities: ['COLOR'] },
      { type: 'input', messageKey: 'StepGoal', label: 'Daily step goal', defaultValue: '10000', attributes: { type: 'number', min: 1 } }
    ]
  },
  { type: 'submit', defaultValue: 'Save' }
];
