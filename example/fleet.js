export class Driver {
  constructor() {
    this.cash = 8420;
    this.today = 1240;
    this.count = 6;
    this.vehicle = 0;
    this.active = -1;
    this.history = [
      {name: "Parcel run", place: "Montignac", pay: 540},
      {name: "Harbor freight", place: "Saint Pierre", pay: 700},
      {name: "Fuel stop", place: "Provins", pay: -85},
      {name: "Road repairs", place: "Entre Deux", pay: -120}
    ];
  }
  finish(job) {
    this.cash = this.cash + job.pay;
    this.today = this.today + job.pay;
    this.count = this.count + 1;
    this.history.push(job);
    this.active = -1;
  }
}

export const fleet = [
  {name: "Cargo van", place: "Montignac", pay: "82%", route: "Light commercial", distance: "650 kg"},
  {name: "Flatbed", place: "Le Moule", pay: "64%", route: "Heavy duty", distance: "3,200 kg"},
  {name: "Pickup", place: "Provins", pay: "93%", route: "Off-road", distance: "900 kg"},
  {name: "Box truck", place: "Saint Pierre", pay: "75%", route: "Freight", distance: "2,400 kg"}
];

export const contracts = [
  {name: "Medical supplies", place: "Saint Pierre", pay: 860, route: "Montignac", distance: "8.4 km"},
  {name: "Fresh produce", place: "Le Moule", pay: 420, route: "Provins", distance: "4.2 km"},
  {name: "Machine parts", place: "Entre Deux", pay: 1120, route: "Saint Pierre", distance: "12.6 km"},
  {name: "Mail delivery", place: "Provins", pay: 560, route: "Tyrone", distance: "5.7 km"},
  {name: "Radio equipment", place: "Tyrone", pay: 710, route: "Lamentin", distance: "7.3 km"},
  {name: "Workshop tools", place: "Montignac", pay: 630, route: "Le Moule", distance: "6.1 km"},
  {name: "Relief packages", place: "Lamentin", pay: 940, route: "Entre Deux", distance: "10.2 km"},
  {name: "Fishing gear", place: "Morton", pay: 380, route: "Figari", distance: "3.5 km"}
];
