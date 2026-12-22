use super::{CommandResult, is_valid_name};
use bevy_ecs::prelude::*;
use std::any::Any;
use std::collections::BTreeMap;
use std::fmt::{Debug, Display};
use std::str::FromStr;

/// A type that a [`Var`] can hold.
pub trait VarValue: Copy + PartialOrd + Debug + Display + FromStr + Send + Sync + 'static {
    /// What to call such a value when something else was typed.
    const DESCRIPTION: &'static str;
}

impl VarValue for i32 {
    const DESCRIPTION: &'static str = "a whole number";
}

impl VarValue for f32 {
    const DESCRIPTION: &'static str = "a number";
}

impl VarValue for bool {
    const DESCRIPTION: &'static str = "true or false";
}

/// A value that can be changed from the console while the game runs.
///
/// Make it a constant, add it with [`App::add_var`](crate::App::add_var), and
/// read it with [`Vars::get`].
#[derive(Clone, Copy, Debug)]
pub struct Var<T> {
    /// What to call it in the console. Must be unique, without spaces or "=",
    /// and not "list".
    pub name: &'static str,
    /// What it does, including its unit.
    pub description: &'static str,
    /// The value it starts with, and is reset to.
    pub default: T,
    /// The lowest value the console accepts.
    pub min: T,
    /// The highest value the console accepts.
    pub max: T,
}

/// The current value of every [`Var`].
#[derive(Resource, Default)]
pub struct Vars {
    slots: BTreeMap<&'static str, Box<dyn Slot>>,
}

impl Vars {
    /// The current value of a variable.
    ///
    /// # Panics
    ///
    /// If the variable was never added to the app.
    pub fn get<T: VarValue>(&self, var: &Var<T>) -> T {
        self.slots
            .get(var.name)
            .and_then(|slot| slot.as_any().downcast_ref::<TypedSlot<T>>())
            .unwrap_or_else(|| panic!("variable \"{}\" is not added to the app", var.name))
            .value
    }

    pub(crate) fn add<T: VarValue>(&mut self, var: Var<T>) {
        assert!(
            is_valid_name(var.name),
            "\"{}\" cannot name a variable",
            var.name
        );
        assert!(
            (var.min..=var.max).contains(&var.default),
            "the default of \"{}\" is not between its min and max",
            var.name
        );
        let slot = TypedSlot {
            var,
            value: var.default,
        };
        let previous = self.slots.insert(var.name, Box::new(slot));
        assert!(
            previous.is_none(),
            "variable \"{}\" is added twice",
            var.name
        );
        log::debug!("Added console variable {} = {}", var.name, var.default);
    }

    pub(crate) fn execute(&mut self, arguments: &str) -> CommandResult {
        if arguments.is_empty() {
            return Err("Missing variable name, try \"help\"".into());
        }
        if arguments == "list" {
            let lines: Vec<_> = self.slots.values().map(|slot| slot.describe()).collect();
            return Ok(lines.join("\n"));
        }
        if let Some((name, value)) = arguments.split_once('=') {
            return self.slot(name.trim())?.set(value.trim());
        }
        match arguments.split_once(' ') {
            None => Ok(self.slot(arguments)?.describe()),
            Some((name, "reset")) => Ok(self.slot(name)?.reset()),
            Some((name, action)) => {
                self.slot(name)?;
                Err(format!(
                    "Unknown action \"{action}\" for variable {name}, try \"help\""
                ))
            }
        }
    }

    fn slot(&mut self, name: &str) -> Result<&mut Box<dyn Slot>, String> {
        self.slots
            .get_mut(name)
            .ok_or_else(|| format!("Unknown variable \"{name}\", try \"var list\""))
    }
}

// Lets variables of different types be kept in one map.
trait Slot: Send + Sync {
    fn as_any(&self) -> &dyn Any;
    fn describe(&self) -> String;
    fn set(&mut self, text: &str) -> CommandResult;
    fn reset(&mut self) -> String;
}

struct TypedSlot<T> {
    var: Var<T>,
    value: T,
}

impl<T: VarValue> TypedSlot<T> {
    fn change(&mut self, value: T) -> String {
        let answer = format!("{} = {value} (was {})", self.var.name, self.value);
        self.value = value;
        answer
    }
}

impl<T: VarValue> Slot for TypedSlot<T> {
    fn as_any(&self) -> &dyn Any {
        self
    }

    fn describe(&self) -> String {
        let Var {
            name,
            description,
            default,
            min,
            max,
        } = self.var;
        let value = self.value;
        format!("{name} = {value} (default {default}, min {min}, max {max}) - {description}")
    }

    fn set(&mut self, text: &str) -> CommandResult {
        let Var { name, min, max, .. } = self.var;
        let value: T = text.parse().map_err(|_| {
            format!(
                "Invalid value for {name}: \"{text}\" is not {}",
                T::DESCRIPTION
            )
        })?;
        // Also rules out NaN, which is not inside any range.
        if !(min..=max).contains(&value) {
            return Err(format!(
                "Invalid value for {name}: {text} is not between {min} and {max}"
            ));
        }
        Ok(self.change(value))
    }

    fn reset(&mut self) -> String {
        self.change(self.var.default)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const SPEED: Var<f32> = Var {
        name: "speed",
        description: "Speed in px/s",
        default: 100.0,
        min: 0.0,
        max: 1000.0,
    };
    const LIVES: Var<i32> = Var {
        name: "lives",
        description: "Lives left",
        default: 3,
        min: 0,
        max: 9,
    };

    fn vars() -> Vars {
        let mut vars = Vars::default();
        vars.add(SPEED);
        vars.add(LIVES);
        vars
    }

    #[test]
    fn sets_and_resets() {
        let mut vars = vars();
        assert_eq!(vars.execute("speed=2.5").unwrap(), "speed = 2.5 (was 100)");
        assert_eq!(vars.get(&SPEED), 2.5);
        assert_eq!(vars.get(&LIVES), 3);
        assert_eq!(
            vars.execute("speed reset").unwrap(),
            "speed = 100 (was 2.5)"
        );
        assert_eq!(vars.get(&SPEED), 100.0);
    }

    #[test]
    fn describes() {
        let mut vars = vars();
        let lives = "lives = 3 (default 3, min 0, max 9) - Lives left";
        assert_eq!(vars.execute("lives").unwrap(), lives);
        let list = vars.execute("list").unwrap();
        assert_eq!(list.lines().count(), 2);
        assert!(list.starts_with(lives));
    }

    #[test]
    fn bad_lines_change_nothing() {
        let mut vars = vars();
        for line in [
            "",
            "nope",
            "nope=1",
            "speed=",
            "speed=x",
            "speed=-1",
            "speed=1001",
            "speed=NaN",
            "speed=inf",
            "lives=2.5",
            "lives=99999999999",
            "speed jump",
            "=1",
        ] {
            assert!(vars.execute(line).is_err(), "\"{line}\" was accepted");
        }
        assert_eq!(vars.get(&SPEED), 100.0);
        assert_eq!(vars.get(&LIVES), 3);
    }

    #[test]
    #[should_panic(expected = "added twice")]
    fn names_are_unique() {
        vars().add(SPEED);
    }
}
