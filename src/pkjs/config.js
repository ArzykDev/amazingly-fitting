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
  { label: 'Weather', value: '9' }
];

module.exports = [
  { type: 'heading', defaultValue: 'Amazingly Fitting' },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Widgets' },
      { type: 'select', messageKey: 'Slot1', label: 'Top widget', defaultValue: '1', options: widgets },
      { type: 'color', messageKey: 'Icon1Color', label: 'Top icon color', defaultValue: '0xFF0000', capabilities: ['COLOR'] },
      { type: 'select', messageKey: 'Slot2', label: 'Bottom widget', defaultValue: '2', options: widgets },
      { type: 'color', messageKey: 'Icon2Color', label: 'Bottom icon color', defaultValue: '0x55AAFF', capabilities: ['COLOR'] },
      { type: 'toggle', messageKey: 'Imperial', label: 'Imperial units (mi, °F)', defaultValue: false }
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
