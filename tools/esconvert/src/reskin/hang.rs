//! Which part of a garment goes on hanging as cloth when it is fitted to a character of the lead's own body type. The
//! hem of a jacket hangs on bones of its own, which the game's cloth simulation moves (`MotionMap`, `ClothPart`): there
//! the garment keeps its skin. Where the cloth is pinned or lies on the body it takes the body's skin, else the body of
//! the character comes through (`reskin`). The share is told at the particles of the simulation, so that it changes as
//! softly as they lie apart. Formats: docs/notes/dressing.md.

use super::{Body, Surface, V3};
use anyhow::{ensure, Context, Result};
use std::collections::HashMap;

/// The file that names the cloth parts and collision shapes of every garment.
pub const MOTION_MAP: &str = "characters_secondary_motion_asset_map";
/// The painted channel that says how far a particle is simulated: 0 at the shoulders, 255 from the waist down.
const SIMULATED: u32 = 0xE4DF_46D5;
/// How far from the body cloth has to lie to hang: nothing at the first distance, wholly from the second on (metres).
/// The simulation and the body's skin part by up to 9 to 22 mm on a character's body.
const HANGS: (f64, f64) = (0.010, 0.022);
/// A vertex without a particle this near belongs to no simulated cloth: none of its skin is kept from the second on.
const REACH: (f64, f64) = (0.040, 0.070);
/// The way along the cloth on which it goes over from the body's skin to hanging free (metres). In a run or a jump
/// simulated cloth rides up a leg by centimetres: where that began within one particle's width, the lower half of flared
/// jeans stood off the upper one in a hard step (game, 2027-01-02).
const GOES_OVER: f64 = 0.20;
/// How many particles a vertex asks.
const ASKED: usize = 5;

fn u32_at(d: &[u8], at: usize) -> Option<u32> {
    Some(u32::from_le_bytes(d.get(at..at + 4)?.try_into().ok()?))
}

fn u64_at(d: &[u8], at: usize) -> Option<u64> {
    Some(u64::from_le_bytes(d.get(at..at + 8)?.try_into().ok()?))
}

/// Where a pointer into the file's only block leads.
fn target_of(d: &[u8], at: usize) -> Option<usize> {
    let to = u64_at(d, at)?.checked_sub(0x5000_0000)? as usize;
    (to < d.len()).then_some(to)
}

/// Which cloth parts each garment has, by the hash of its model.
pub struct MotionMap(HashMap<u64, Vec<u64>>);

impl MotionMap {
    /// An entry is the model's hash, two empty words and a pointer to its list; a list is a u32 (low three bits: how
    /// many cloth parts, the rest: how many collision shapes) and the hashes.
    pub fn read(d: &[u8]) -> Result<MotionMap> {
        let cloth_of = |at: usize| -> Option<(u64, Vec<u64>)> {
            let model = u64_at(d, at)?;
            if model == 0 || u64_at(d, at + 8)? != 0 || u64_at(d, at + 16)? != 0 {
                return None;
            }
            let list = target_of(d, at + 24)?;
            let counts = u32_at(d, list)? as usize;
            d.get(list + 4 + 8 * ((counts & 7) + (counts >> 3)) - 1)?;
            let cloth = (0..counts & 7).map(|i| u64_at(d, list + 4 + 8 * i));
            Some((model, cloth.collect::<Option<_>>()?))
        };
        let map: HashMap<u64, Vec<u64>> = (0..d.len()).step_by(16).filter_map(cloth_of).collect();
        ensure!(!map.is_empty(), "no list of cloth parts in {MOTION_MAP}");
        Ok(MotionMap(map))
    }

    pub fn cloth_of(&self, model: u64) -> &[u64] {
        self.0.get(&model).map_or(&[], Vec::as_slice)
    }
}

/// The particles of a cloth part in its closest detail level: where they lie on the garment as it is made, and how far
/// each is simulated (0 to 1).
struct ClothPart {
    points: Vec<V3>,
    simulated: Vec<f64>,
}

impl ClothPart {
    fn read(d: &[u8]) -> Option<ClothPart> {
        const LEVEL: usize = 0x20;
        let n = u32_at(d, LEVEL + 0x138)? as usize;
        let at = target_of(d, LEVEL + 0x08)?;
        let points = d.get(at..at.checked_add(n.checked_mul(16)?)?)?;
        let points: Vec<V3> = points
            .chunks_exact(16)
            .map(|p| [0, 4, 8].map(|a| f32::from_le_bytes(p[a..a + 4].try_into().unwrap()) as f64))
            .collect();
        let channels = target_of(d, LEVEL + 0x238)?;
        let simulated = (0..u32_at(d, LEVEL + 0x230)? as usize)
            .map(|i| channels + 24 * i)
            .find(|at| u32_at(d, *at) == Some(SIMULATED))?;
        let paint = target_of(d, simulated + 16)?;
        let paint = d.get(paint..paint + n)?;
        let sound = points.iter().flatten().all(|x| x.abs() < 3.0);
        (n > 0 && sound && u32_at(d, simulated + 8)? as usize == n).then(|| ClothPart {
            points,
            simulated: paint.iter().map(|x| *x as f64 / 255.0).collect(),
        })
    }
}

fn ramp(x: f64, (from, to): (f64, f64)) -> f64 {
    ((x - from) / (to - from)).clamp(0.0, 1.0)
}

/// What each particle keeps of its simulation (`simulated`): as much as it lies off the body (`free`), and the less the
/// nearer one is that the simulation moves and the body holds.
fn go_over(points: &[V3], simulated: &[f64], free: &[f64]) -> Vec<f64> {
    let held: Vec<f64> = simulated
        .iter()
        .zip(free)
        .map(|(x, free)| x * (1.0 - free))
        .collect();
    let most_at = |p: &V3| {
        let near = points.iter().zip(&held).filter(|(_, held)| **held > 0.0);
        near.map(|(q, held)| {
            let far = (0..3).map(|a| (p[a] - q[a]).powi(2)).sum::<f64>().sqrt();
            1.0 - held + far / GOES_OVER
        })
        .fold(1.0, f64::min)
    };
    (0..points.len())
        .map(|i| simulated[i] * free[i].min(most_at(&points[i])))
        .collect()
}

/// The cloth of a garment: how much of its own skin it keeps at each particle.
pub struct Hang {
    points: Vec<V3>,
    keeps: Vec<f64>,
}

impl Hang {
    /// `parts`: the files of the garment's cloth parts, `vertices`: those of its model. None: nothing of it hangs free.
    pub fn of(parts: &[Vec<u8>], vertices: &[V3], body: &Body) -> Option<Hang> {
        let mut hang = Hang {
            points: Vec::new(),
            keeps: Vec::new(),
        };
        for part in parts.iter().filter_map(|d| ClothPart::read(d)) {
            hang.points.extend(part.points);
            hang.keeps.extend(part.simulated);
        }
        let surface = Surface::of(body);
        // how far the garment lies from the body around each particle; the particles themselves lie beside it
        let mut heights = vec![(0.0, 0.0); hang.points.len()];
        for p in vertices {
            let height = surface.bind(body, p).map_or(f64::MAX, |b| b.height);
            for (i, _, w) in hang.near(p) {
                heights[i].0 += w * height.clamp(0.0, HANGS.1);
                heights[i].1 += w;
            }
        }
        let free: Vec<f64> = heights
            .iter()
            .map(|(height, sum)| {
                if *sum > 0.0 {
                    ramp(height / sum, HANGS)
                } else {
                    0.0
                }
            })
            .collect();
        hang.keeps = go_over(&hang.points, &hang.keeps, &free);
        hang.keeps.iter().any(|x| *x > 0.0).then_some(hang)
    }

    /// The particles around a point: which, how far, and its weight (one in all).
    fn near(&self, p: &V3) -> Vec<(usize, f64, f64)> {
        let mut near: Vec<(usize, f64, f64)> = Vec::with_capacity(ASKED + 1);
        for (i, q) in self.points.iter().enumerate() {
            let far = (0..3).map(|a| (p[a] - q[a]).powi(2)).sum::<f64>();
            if near.len() == ASKED && near[ASKED - 1].1 <= far {
                continue;
            }
            near.insert(near.partition_point(|x| x.1 <= far), (i, far, 0.0));
            near.truncate(ASKED);
        }
        for x in &mut near {
            x.1 = x.1.sqrt();
            x.2 = 1.0 / (x.1 + 0.001).powi(2);
        }
        let sum: f64 = near.iter().map(|x| x.2).sum();
        near.iter_mut().for_each(|x| x.2 /= sum);
        near
    }

    /// How much of its own skin a vertex keeps.
    pub fn share(&self, p: &V3) -> f64 {
        let near = self.near(p);
        let Some(nearest) = near.first() else {
            return 0.0;
        };
        let keeps: f64 = near.iter().map(|(i, _, w)| w * self.keeps[*i]).sum();
        keeps * (1.0 - ramp(nearest.1, REACH))
    }
}

/// What of a model hangs free; `file` gives a file of the game by its hash.
pub fn hang_of(
    map: &MotionMap,
    model: u64,
    d: &[u8],
    virt: usize,
    body: &Body,
    file: &dyn Fn(u64) -> Result<Vec<u8>>,
) -> Result<Option<Hang>> {
    let parts = map
        .cloth_of(model)
        .iter()
        .map(|part| file(*part).with_context(|| format!("cloth part {part:016X}")))
        .collect::<Result<Vec<_>>>()?;
    if parts.is_empty() {
        return Ok(None);
    }
    let vertices: Vec<V3> = super::models(d, virt)?
        .iter()
        .flat_map(|m| &m.streams)
        .flat_map(|s| (0..s.n).map(|v| s.position(d, v)))
        .collect();
    Ok(Hang::of(&parts, &vertices, body))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn put(d: &mut [u8], at: usize, b: &[u8]) {
        d[at..at + b.len()].copy_from_slice(b);
    }

    fn pointer(at: u64) -> [u8; 8] {
        (0x5000_0000 | at).to_le_bytes()
    }

    #[test]
    fn a_garments_cloth_parts_are_the_first_group_of_its_list() {
        let mut d = vec![0u8; 0x100];
        put(&mut d, 0x20, &7u64.to_le_bytes());
        put(&mut d, 0x38, &pointer(0x80));
        put(&mut d, 0x80, &(2u32 | 1 << 3).to_le_bytes());
        for (i, hash) in [11u64, 12, 13].iter().enumerate() {
            put(&mut d, 0x84 + 8 * i, &hash.to_le_bytes());
        }
        let map = MotionMap::read(&d).unwrap();
        assert_eq!(map.cloth_of(7), [11, 12]);
        assert!(map.cloth_of(8).is_empty());
        put(&mut d, 0x80, &(2u32 | 90 << 3).to_le_bytes()); // a list longer than the file
        assert!(MotionMap::read(&d).is_err());
    }

    /// A cloth part of two particles one over the other, the lower one simulated.
    fn part(x: f32) -> Vec<u8> {
        let mut d = vec![0u8; 0x400];
        put(&mut d, 0x20 + 0x138, &2u32.to_le_bytes());
        put(&mut d, 0x20 + 0x08, &pointer(0x300));
        for (i, z) in [0.2f32, -0.2].iter().enumerate() {
            put(&mut d, 0x300 + 16 * i, &x.to_le_bytes());
            put(&mut d, 0x308 + 16 * i, &z.to_le_bytes());
        }
        put(&mut d, 0x20 + 0x230, &1u32.to_le_bytes());
        put(&mut d, 0x20 + 0x238, &pointer(0x340));
        put(&mut d, 0x340, &SIMULATED.to_le_bytes());
        put(&mut d, 0x348, &2u32.to_le_bytes());
        put(&mut d, 0x350, &pointer(0x380));
        put(&mut d, 0x380, &[0, 255]);
        d
    }

    /// The knee of flared jeans is held, the hem 30 cm below hangs: no step between them.
    #[test]
    fn cloth_goes_over_from_the_body_to_hanging_bit_by_bit() {
        let points: Vec<V3> = (0..7).map(|i| [0.0, 0.0, -0.05 * i as f64]).collect();
        let free = [0.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0];
        let keeps = go_over(&points, &[1.0; 7], &free);
        assert!(keeps.windows(2).all(|x| x[1] - x[0] < 0.26), "{keeps:?}");
        assert!(keeps[0] == 0.0 && keeps[4] > 0.99 && keeps[6] == 1.0);
        // what the simulation pins itself holds nothing back
        assert_eq!(go_over(&points, &free, &free)[1], 1.0);
    }

    /// A wall at x = 0 that faces +x.
    fn wall() -> Body {
        let mut wall = Body::empty();
        wall.points = vec![[0.0, -1.0, -1.0], [0.0, 1.0, -1.0], [0.0, 0.0, 1.0]];
        wall.triangles = vec![[0, 1, 2]];
        wall
    }

    #[test]
    fn only_simulated_cloth_off_the_body_goes_on_hanging() {
        let at = |x: f64| [[x, 0.0, 0.2], [x, 0.0, -0.2]];
        let hang = Hang::of(&[part(0.03)], &at(0.03), &wall()).expect("the hem hangs free");
        assert!(
            hang.share(&[0.03, 0.0, 0.2]) < 0.01,
            "the shoulder is pinned"
        );
        assert!(hang.share(&[0.03, 0.0, -0.2]) > 0.99);
        assert_eq!(hang.share(&[0.13, 0.0, -0.2]), 0.0, "no particle there");
        assert!(
            Hang::of(&[part(0.005)], &at(0.005), &wall()).is_none(),
            "tight"
        );
        assert!(Hang::of(&[vec![0; 0x400]], &at(0.03), &wall()).is_none());
    }
}
