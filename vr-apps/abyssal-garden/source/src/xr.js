// ============================================================================
// VR (Brokild VR): the same scene in a headset, through WebGPU in WebXR
// ============================================================================
// Added for the Brokild VR page (2026); the rest is Maksymilian Dendura's Abyssal Garden (MIT, see LICENSE), changed
// only where the headset needs it (a camera per eye, the targets sized to the eye, the colour format of the headset's
// texture, a lighter vignette). This first version is a probe as much as a port: it tells whether the headset's
// browser can draw WebGPU in VR at all (XRGPUBinding), and how fast this scene runs there, and shows the figures on the
// page when you take the headset off.
//
// In the headset: the left stick swims where you look (forward, back, sideways), the right stick turns in steps of
// 30 degrees (left/right) and goes up and down (forward/back), a trigger held swims faster. The seabed and the rock
// stop you as on the screen (collide() in main.js).
const XRS = { session: null, binding: null, layer: null, ref: null, pipes: {}, yaw: 0, snap: 0, last: 0, n: 0, t0: 0, dts: [], vpOff: 0, fmt: '', w: 0, h: 0 };
const vrBtn = $('vr'), vrSay = (s) => { $('vs').textContent = s; };
const SCALE = () => +($('vq')?.value || 0.6), DIST = () => +($('vd')?.value || 0.7);

// one eye's camera into the scene's uniforms: the view from the eye's pose, the projection from the headset's
// (asymmetric) matrix. The scene's projection is reversed-z with the far plane at infinity: clip z = NEAR, w = depth
// along the view. The screen-space passes rebuild a ray as fwd + right * ndc.x * right.w + up * ndc.y * up.w, so the
// frustum's off-centre is folded into fwd (still one along the view axis, so depths along rays stay right).
function xrEyeMatrix(ey, m) {
  const P = ey.P, a = P[0], b = P[5], c = P[8], d = P[9];
  const R = ey.R, U = ey.U, Fw = ey.Fw, e = ey.pos;
  const dot = (v) => v[0] * e[0] + v[1] * e[1] + v[2] * e[2];
  m[0] = a * R[0] - c * Fw[0]; m[4] = a * R[1] - c * Fw[1]; m[8] = a * R[2] - c * Fw[2]; m[12] = -(a * dot(R) - c * dot(Fw));
  m[1] = b * U[0] - d * Fw[0]; m[5] = b * U[1] - d * Fw[1]; m[9] = b * U[2] - d * Fw[2]; m[13] = -(b * dot(U) - d * dot(Fw));
  m[2] = 0; m[6] = 0; m[10] = 0; m[14] = NEAR;
  m[3] = Fw[0]; m[7] = Fw[1]; m[11] = Fw[2]; m[15] = -dot(Fw);
  m[32] = e[0]; m[33] = e[1]; m[34] = e[2];
  m[36] = R[0]; m[37] = R[1]; m[38] = R[2]; m[39] = 1 / a;
  m[40] = U[0]; m[41] = U[1]; m[42] = U[2]; m[43] = 1 / b;
  const ox = c / a, oy = d / b;
  m[44] = Fw[0] + R[0] * ox + U[0] * oy; m[45] = Fw[1] + R[1] * ox + U[1] * oy; m[46] = Fw[2] + R[2] * ox + U[2] * oy; m[47] = NEAR;
  m[59] = ey.srgb ? 2 : 1;
}

// a quaternion (x, y, z, w) turned by yaw about the world's up, then a unit vector through it
const qv = (q, yaw, x, y, z, out) => {
  const [qx, qy, qz, qw] = q;
  // v' = q v q*
  const tx = 2 * (qy * z - qz * y), ty = 2 * (qz * x - qx * z), tz = 2 * (qx * y - qy * x);
  const vx = x + qw * tx + (qy * tz - qz * ty), vy = y + qw * ty + (qz * tx - qx * tz), vz = z + qw * tz + (qx * ty - qy * tx);
  const c = cos(yaw), s = sin(yaw);
  out[0] = c * vx + s * vz; out[1] = vy; out[2] = -s * vx + c * vz; return out;
};
const EYES = [0, 1].map(() => ({ first: false, P: null, R: [0, 0, 0], U: [0, 0, 0], Fw: [0, 0, 0], pos: [0, 0, 0], view: null, pipe: null, vp: null, srgb: false }));
const HR = [0, 0, 0], HF = [0, 0, 0], HU = [0, 0, 0], HP = [0, 0, 0];

function xrFrame(t, xf) {
  const s = XRS.session; if (!s) return;
  s.requestAnimationFrame(xrFrame);
  const pose = xf.getViewerPose(XRS.ref); if (!pose) return;
  const dtr = XRS.last ? t - XRS.last : 16; XRS.last = t;
  if (XRS.n++ > 30 && dtr < 1e3) XRS.dts.push(dtr);                  // (the first half second is the headset settling)
  let dt = dtr / 1000; if (dt > 0.1) dt = 0.1;
  F[TIME] += dt;
  // the sticks and triggers
  let lx = 0, ly = 0, rx = 0, ry = 0, fast = 0;
  for (const src of s.inputSources) {
    const gp = src.gamepad; if (!gp) continue;
    const ax = gp.axes.length >= 4 ? [gp.axes[2], gp.axes[3]] : [gp.axes[0] || 0, gp.axes[1] || 0];
    if (src.handedness === 'left') { lx = ax[0]; ly = ax[1]; } else { rx = ax[0]; ry = ax[1]; }
    if (gp.buttons[0] && gp.buttons[0].value > 0.5) fast = 1;
  }
  const dz = (v) => (abs(v) < 0.15 ? 0 : v);
  if (abs(rx) > 0.7 && !XRS.snap) { XRS.yaw -= Math.sign(rx) * PI / 6; XRS.snap = 1; }
  if (abs(rx) < 0.3) XRS.snap = 0;
  // where the head looks, in the world (the rig turned by the snap turns)
  const o = pose.transform.orientation, q = [o.x, o.y, o.z, o.w];
  qv(q, XRS.yaw, 1, 0, 0, HR); qv(q, XRS.yaw, 0, 0, -1, HF); qv(q, XRS.yaw, 0, 1, 0, HU);
  {
    const sp = fast ? 14 : 4.5, k = 1 - exp(-dt * 4.5), mf = -dz(ly), mr = dz(lx), mu = -dz(ry);
    const vx = F[VX] + ((HF[0] * mf + HR[0] * mr) * sp - F[VX]) * k, vy = F[VY] + ((HF[1] * mf + HR[1] * mr + mu) * sp - F[VY]) * k, vz = F[VZ] + ((HF[2] * mf + HR[2] * mr) * sp - F[VZ]) * k;
    let x = F[CX] + vx * dt, y = F[CY] + vy * dt, z = F[CZ] + vz * dt;
    const rad = sqrt(x * x + z * z); if (rad > 150) { x *= 150 / rad; z *= 150 / rad; }
    y = y < -52 ? -52 : y > -1.2 ? -1.2 : y;
    F[VX] = vx; F[VY] = vy; F[VZ] = vz; F[MX] = x - F[CX]; F[MY] = y - F[CY]; F[MZ] = z - F[CZ];
    collide();
  }
  // culling from the head: its forward, its horizontal right, a wide frustum (both eyes, and the head turning)
  const hl = hypot(HR[0], HR[2]) || 1;
  F[FX] = HF[0]; F[FY] = HF[1]; F[FZ] = HF[2]; F[RX] = HR[0] / hl; F[RZ] = HR[2] / hl; F[UX] = HU[0]; F[UY] = HU[1]; F[UZ] = HU[2];
  XR.cull = 1.6; det = DIST();
  // each eye: its pose (the head's position in the room, turned with the rig, added to the swimmer), its picture
  for (let i = 0; i < pose.views.length && i < 2; i++) {
    const v = pose.views[i], ey = EYES[i], sub = XRS.binding.getViewSubImage(XRS.layer, v), vp = sub.viewport;
    if (vp.x || vp.y) XRS.vpOff = 1;
    setTargets(vp.width & ~1, vp.height & ~1);
    UB[52] = W; UB[53] = H; UB[54] = 1 / W; UB[55] = 1 / H;
    const vo = v.transform.orientation, vq = [vo.x, vo.y, vo.z, vo.w], p = v.transform.position;
    qv(vq, XRS.yaw, 1, 0, 0, ey.R); qv(vq, XRS.yaw, 0, 1, 0, ey.U); qv(vq, XRS.yaw, 0, 0, -1, ey.Fw);
    qv([0, 0, 0, 1], XRS.yaw, p.x, p.y, p.z, HP);
    ey.pos[0] = F[CX] + HP[0]; ey.pos[1] = F[CY] + HP[1]; ey.pos[2] = F[CZ] + HP[2];
    ey.P = v.projectionMatrix; ey.first = i === 0;
    ey.view = sub.colorTexture.createView(sub.getViewDescriptor()); ey.vp = vp;
    ey.pipe = XRS.pipe; ey.srgb = XRS.srgb;
    XR.eye = ey; render(); XR.eye = null;
  }
  XRS.w = W; XRS.h = H;
}

async function enterVR() {
  if (XRS.session) return;
  try {
    const s = await navigator.xr.requestSession('immersive-vr', { requiredFeatures: ['webgpu'], optionalFeatures: ['local-floor'] });
    XRS.binding = new XRGPUBinding(s, device);
    XRS.fmt = XRS.binding.getPreferredColorFormat();
    XRS.srgb = /srgb/.test(XRS.fmt);
    XRS.pipe = XRS.pipes[XRS.fmt] || (XRS.pipes[XRS.fmt] = postPipe(XRS.fmt));
    XRS.layer = XRS.binding.createProjectionLayer({ colorFormat: XRS.fmt, scaleFactor: SCALE() });
    s.updateRenderState({ layers: [XRS.layer] });
    XRS.ref = await s.requestReferenceSpace('local');
    XRS.session = s; XR.on = true; XRS.yaw = -F[YAW]; XRS.n = 0; XRS.last = 0; XRS.dts = []; XRS.t0 = performance.now(); XRS.vpOff = 0;
    sound();
    s.addEventListener('end', leftVR);
    s.requestAnimationFrame(xrFrame);
    vrSay('In VR');
  } catch (e) {
    vrSay('Could not enter VR with WebGPU: ' + (e && e.message ? e.message : e));
  }
}
// out of the headset: the screen's own loop again, and the figures from the headset on the page
function leftVR() {
  const d = XRS.dts.slice().sort((a, b) => a - b), n = d.length;
  XRS.session = null; XR.on = false; XR.cull = 0; W = H = 0; resize();
  if (!n) { vrSay('Back from VR (too short to measure).'); return; }
  const avg = d.reduce((a, b) => a + b, 0) / n, p99 = d[min(n - 1, floor(n * 0.99))], worst = d[n - 1], slow = d.filter((x) => x > 1000 / 60).length;
  vrSay(`Last time in VR: ${(1000 / avg).toFixed(0)} fps on average (${avg.toFixed(1)} ms a frame), 1 % of frames over ${p99.toFixed(1)} ms, worst ${worst.toFixed(0)} ms, ` +
    `${(slow * 100 / n).toFixed(0)} % slower than 60 fps · ${XRS.w}x${XRS.h} per eye (scale ${SCALE()}), draw distance ${DIST()}, detail ${['High', 'Medium', 'Low'][LV]}, ` +
    `${(n / 60) | 0} s measured, texture ${XRS.fmt}${XRS.vpOff ? ', side-by-side (!)' : ''}`);
}

// what this browser can do, said beside the button
(async () => {
  if (!vrBtn) return;
  if (!navigator.xr) { vrSay('No WebXR in this browser.'); return; }
  const vr = await navigator.xr.isSessionSupported('immersive-vr').catch(() => false);
  if (!vr) { vrSay('No VR headset here (open this page in the headset\'s browser).'); return; }
  if (typeof XRGPUBinding === 'undefined') { vrSay('This browser has WebXR but not WebGPU in WebXR (XRGPUBinding): the scene cannot be drawn in the headset here.'); return; }
  vrBtn.hidden = false; vrBtn.onclick = enterVR;
  vrSay('WebGPU in WebXR: available. Enter VR to measure.');
})();
