// Sets up an empty Home Assistant, adds the simulated monitor and takes the pictures.
// Started by run.sh, with the number of entities that must appear as argument.
const { chromium } = require("/work/node_modules/playwright-core");
const HA = "http://homeassistant:8123";
const CLIENT = HA + "/";
const DEVICE = "AG ONE";
const expected = Number(process.argv[2]);
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
let token, page;

async function call(path, body) {
  const form = body instanceof URLSearchParams;
  const reply = await fetch(HA + path, {
    method: body ? "POST" : "GET",
    headers: {
      ...(token && { Authorization: `Bearer ${token}` }),
      ...(body && !form && { "Content-Type": "application/json" }),
    },
    body: body && (form ? body : JSON.stringify(body)),
    signal: AbortSignal.timeout(10000),
  });
  if (!reply.ok) throw new Error(`${path.split("?")[0]}: HTTP ${reply.status}`);
  return reply.json();
}

async function until(what, seconds, check) {
  let last;
  for (const end = Date.now() + seconds * 1000; Date.now() < end; await sleep(500)) {
    try {
      if ((last = await check()) === true) return;
    } catch (error) {
      last = error.message;
    }
  }
  throw new Error(`Waited ${seconds} s for ${what}, last: ${last}`);
}

// The entities that are available, and since when.
async function available() {
  const states = await call("/api/states");
  return states
    .filter((s) => s.attributes.friendly_name?.startsWith(DEVICE + " "))
    .filter((s) => s.state !== "unavailable")
    .map((s) => `${s.entity_id} ${s.last_changed}`)
    .sort();
}

async function setUp() {
  await until("Home Assistant", 180, async () => !!(await call("/api/onboarding")));
  // The user only exists in this container, which run.sh removes at the end.
  const { auth_code } = await call("/api/onboarding/users", {
    client_id: CLIENT,
    name: "Example",
    username: "example",
    password: crypto.randomUUID(),
    language: "en",
  });
  const login = await call(
    "/auth/token",
    new URLSearchParams({
      grant_type: "authorization_code",
      code: auth_code,
      client_id: CLIENT,
    }),
  );
  token = login.access_token;
  // Without these the web page keeps showing the welcome steps.
  await call("/api/onboarding/core_config", {});
  await call("/api/onboarding/analytics", {});
  await call("/api/onboarding/integration", { client_id: CLIENT, redirect_uri: CLIENT });
  const flow = "/api/config/config_entries/flow";
  let step = await call(flow, { handler: "esphome" });
  step = await call(`${flow}/${step.flow_id}`, { host: "monitor", port: 6053 });
  if (step.type !== "create_entry")
    throw new Error(`Adding the monitor stopped at ${JSON.stringify(step.errors)}`);
  // Until then a message at the bottom covers part of the page.
  await until("the end of the start", 180, async () => {
    const { state } = await call("/api/config");
    return state === "RUNNING" || state;
  });
  let now = [];
  await until(`${expected} entities`, 60, async () => {
    const last = now;
    now = await available();
    if (now.length !== expected) return `${now.length} entities`;
    return now.join() === last.join() || "still changing";
  });
  return now;
}

async function main() {
  const before = await setUp();
  const browser = await chromium.launch();
  const context = await browser.newContext({
    viewport: { width: 620, height: 3600 },
    deviceScaleFactor: 2,
    locale: "en-GB",
  });
  await context.addInitScript(
    ([access_token, hassUrl]) =>
      localStorage.setItem(
        "hassTokens",
        JSON.stringify({
          access_token,
          token_type: "Bearer",
          expires_in: 1800,
          expires: Date.now() + 1800000,
          hassUrl,
          clientId: hassUrl + "/",
          refresh_token: "",
        }),
      ),
    [token, HA],
  );
  page = await context.newPage();
  const cards = page.locator("ha-device-entities-card");
  await page.goto(HA + "/config/devices/dashboard");
  const device = await page.waitForFunction((name) => {
    const devices = document.querySelector("home-assistant")?.hass?.devices;
    return Object.values(devices ?? {}).find((d) => d.name === name)?.id;
  }, DEVICE);
  const open = async (width, height) => {
    await page.setViewportSize({ width, height });
    await page.goto(`${HA}/config/devices/device/${await device.jsonValue()}`);
    await cards.nth(2).waitFor();
    await page.evaluate(() => document.fonts.ready);
    await sleep(1500); // icons load one by one, without an event at the end
  };

  await open(620, 3600);
  for (const name of ["Sensors", "Configuration", "Diagnostic"]) {
    const card = cards.filter({
      has: page.getByRole("heading", { name, exact: true }),
    });
    await card.screenshot({ path: `/work/pictures/${name.toLowerCase()}.png` });
  }

  for (const label of ["LED Mode", "Display Page"]) {
    await open(620, 1100);
    const row = page.locator("hui-select-entity-row").filter({ hasText: label });
    await row.evaluate((e) => e.scrollIntoView({ block: "center" }));
    await row.locator("ha-select").click();
    await sleep(1000); // the menu opens with an animation
    const boxes = [await row.boundingBox()];
    for (const item of await row.locator("ha-dropdown-item").all())
      boxes.push(await item.boundingBox());
    const top = Math.min(...boxes.map((b) => b.y)) - 12;
    const bottom = Math.max(...boxes.map((b) => b.y + b.height)) + 4;
    await page.screenshot({
      path: `/work/pictures/menu-${label.toLowerCase().replace(" ", "-")}.png`,
      clip: { x: 0, y: top, width: 620, height: bottom - top },
    });
  }

  const light = (await call("/api/states")).find((s) =>
    s.entity_id.startsWith("light."),
  );
  await call("/api/services/light/turn_on", {
    entity_id: light.entity_id,
    rgb_color: [160, 60, 255],
    brightness: 255,
  });
  await open(1000, 900);
  await cards.getByText("Left LED Notification Color", { exact: true }).click();
  await page.locator("ha-more-info-dialog ha-icon-button-toggle").last().click();
  await page.mouse.move(5, 5);
  await sleep(1500);
  await page
    .locator("ha-more-info-dialog dialog[open]")
    .screenshot({ path: "/work/pictures/color.png" });
  // A picture taken while the monitor was away shows "Unavailable".
  const after = await available();
  const changed = before.filter((entity) => !after.includes(entity));
  if (changed.length)
    throw new Error(
      `Was the monitor away? Changed during the pictures: ${changed.join(", ")}`,
    );
  await browser.close();
}

main().catch(async (error) => {
  console.error(error.message.slice(0, 1500));
  if (page) {
    await page.screenshot({ path: "/work/failed.png" }).catch(() => {});
    console.error(`Page ${page.url()}, see failed.png in the build folder`);
  }
  process.exit(1);
});
