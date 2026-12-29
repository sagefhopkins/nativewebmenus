import { Driver, contracts, fleet } from './fleet.js';

const driver = new Driver();
const titles = ["Welcome back, Sage", "Contract board", "Your garage", "Your wallet"];
const tips = ["Pick a contract and take the scenic route.", "Choose a route to see the pickup and payout.", "Choose the vehicle for your next run.", "Review recent payments and expenses."];
const lists = ["Available contracts", "All contracts", "Your vehicles", "Recent activity"];
const filters = ["View all", "Next four", "Show active", "Newest first"];
let tab = 0;
let offset = 0;
let selection = 0;
let reverse = false;
let busy = false;
let notice = "";
const text = (id, value) => ui.setText(id, value);

function money(amount) {
  if (amount < 0) { return "-$" + -amount; }
  return "$" + amount;
}

function rowIndex(i) {
  if (tab === 3 && !reverse) { return driver.history.length - 1 - i; }
  return offset + i;
}

function rows() {
  if (tab === 2) { return fleet; }
  if (tab === 3) { return driver.history; }
  return contracts;
}

function detail(label, value) {
  label.forEach((key, i) => text("key" + i, key));
  value.forEach((item, i) => text("value" + i, item));
}

function render() {
  const vehicle = fleet[driver.vehicle];
  const list = rows();
  const item = list[selection];
  if (tab === 2) {
    ui.setBackgroundImage("banner", "");
    ui.setImage("vehicle", "images/fleet.jpg#0," + selection * 256 + ",1024,256");
  } else {
    ui.setImage("vehicle", "");
    ui.setBackgroundImage("banner", "images/coast.png");
  }
  text("greeting", titles[tab]);
  text("note", notice || tips[tab]);
  text("listTitle", lists[tab]);
  text("filter", filters[tab]);
  if (tab === 1 && offset === 4) { text("filter", "First four"); }
  if (tab === 3 && !reverse) { text("filter", "Oldest first"); }
  const stats = [money(driver.cash), money(driver.today), driver.count, vehicle.name];
  let headings = ["CONTRACT", "DESTINATION", "PAYOUT"];
  if (tab === 2) { headings = ["VEHICLE", "LOCATION", "FUEL"]; }
  if (tab === 3) { headings = ["DESCRIPTION", "LOCATION", "AMOUNT"]; }
  headings.forEach((heading, i) => text("col" + i, heading));
  stats.forEach((value, i) => {
    text("metric" + i, value);
    ui.active("nav" + i, tab === i);
    const id = rowIndex(i);
    const row = list[id];
    text("name" + i, row.name);
    text("route" + i, row.place);
    if (tab === 2) { text("price" + i, row.pay); }
    else { text("price" + i, money(row.pay)); }
    ui.active("pick" + i, selection === id);
    if (selection === id) { text("pick" + i, "Selected"); }
    else { text("pick" + i, "View"); }
  });
  text("title", item.name);
  if (tab === 2) {
    text("status", "FLEET DETAILS");
    text("caption", item.route);
    detail(["Location", "Fuel", "Capacity"], [item.place, item.pay, item.distance]);
    if (driver.vehicle === selection) { text("action", "Browse contracts"); }
    else { text("action", "Use this vehicle"); }
    return;
  }
  if (tab === 3) {
    text("status", "TRANSACTION DETAILS");
    text("caption", "Local account activity");
    detail(["Location", "Amount", "Status"], [item.place, money(item.pay), "Settled"]);
    text("action", "Return to overview");
    return;
  }
  text("status", "CONTRACT PREVIEW");
  text("caption", "Pickup in " + item.route);
  detail(["Distance", "Vehicle", "Payout"], [item.distance, vehicle.name, money(item.pay)]);
  text("action", "Accept contract");
  if (driver.active === selection) {
    text("status", "ACTIVE DELIVERY");
    text("action", "Complete delivery");
  } else {
    if (driver.active >= 0) { text("action", "View active delivery"); }
  }
}

function go(page) {
  if (busy) { return; }
  tab = page;
  notice = "";
  offset = 0;
  reverse = false;
  selection = rowIndex(0);
  if (tab === 2) { selection = driver.vehicle; }
  if (tab < 2 && driver.active >= 0) {
    selection = driver.active;
    if (selection >= 4) { offset = 4; }
    notice = "Delivery in progress. Complete it to collect your payout.";
  }
  render();
}

function pick(i) {
  if (busy) { return; }
  selection = rowIndex(i);
  render();
}

function toggleFilter() {
  if (busy) { return; }
  if (tab === 0) { go(1); return; }
  if (tab === 2) { go(2); return; }
  if (tab === 1) { offset = 4 - offset; }
  if (tab === 3) { reverse = !reverse; }
  pick(0);
}

async function settle(job) {
  const checks = await Promise.all([game.callAsync("delivery", job.name), Promise.resolve(job.pay)]);
  if (checks[0] === "ok") {
    driver.finish(job);
    busy = false;
    go(3);
    text("note", "Delivery complete. " + money(checks[1]) + " added to your wallet.");
  }
}

function act() {
  if (busy) { return; }
  if (tab === 3) { go(0); return; }
  if (tab === 2) {
    if (driver.vehicle === selection) { go(1); return; }
    if (driver.active >= 0) { text("note", "Finish your delivery before switching vehicles."); return; }
    driver.vehicle = selection;
    go(0);
    text("note", fleet[driver.vehicle].name + " ready for pickup.");
    return;
  }
  if (driver.active === selection) {
    busy = true;
    text("action", "Processing...");
    settle(contracts[selection]).catch(reason => {
      busy = false;
      render();
      text("note", "Payout unavailable. Try again.");
    });
    return;
  }
  if (driver.active < 0) { driver.active = selection; }
  go(1);
}

function harborBack() {
  if (tab === 0) { ui.close(); return; }
  go(0);
}

go(0);
