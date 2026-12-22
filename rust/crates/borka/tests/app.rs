use borka::prelude::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
enum Place {
    Home,
    Away,
    Empty,
}

impl Scene for Place {
    const ALL: &'static [Self] = &[Self::Home, Self::Away, Self::Empty];

    fn name(self) -> &'static str {
        match self {
            Self::Home => "home",
            Self::Away => "away",
            Self::Empty => "empty",
        }
    }
}

fn count<T: Component>(app: &mut App) -> usize {
    app.world_mut().query::<&T>().iter(app.world()).count()
}

fn scenes_app() -> App {
    let mut app = App::new("Test", uvec2(16, 16));
    app.add_scenes(Place::Home)
        .add_systems(OnEnter(Place::Home), |mut commands: Commands| {
            commands.spawn(Position::default());
        })
        .add_systems(OnEnter(Place::Away), |mut commands: Commands| {
            commands.spawn_batch([Position::default(), Position::default()]);
        });
    app.start().unwrap();
    app
}

#[test]
fn a_scene_replaces_the_last_one() {
    #[derive(Component)]
    struct Survivor;

    let mut app = scenes_app();
    app.world_mut().spawn(Survivor);
    assert_eq!(count::<Position>(&mut app), 1);

    app.execute("scene away").unwrap();
    app.step(0.1);
    assert_eq!(count::<Position>(&mut app), 2);
    assert_eq!(count::<Survivor>(&mut app), 1);

    app.execute("scene away").unwrap();
    app.step(0.1);
    assert_eq!(count::<Position>(&mut app), 2, "reloading did not replace");

    app.execute("scene empty").unwrap();
    app.step(0.1);
    assert_eq!(count::<Position>(&mut app), 0);
}

#[test]
fn scenes_know_how_long_they_have_been_loaded() {
    let mut app = scenes_app();
    app.step(0.5);
    app.step(0.5);
    let elapsed = |app: &App| {
        let time = app.world().resource::<Time>();
        app.world().resource::<Scenes<Place>>().elapsed(time)
    };
    assert_eq!(elapsed(&app), 1.0);
    app.world_mut()
        .resource_mut::<Scenes<Place>>()
        .load(Place::Home);
    app.step(0.25);
    assert_eq!(elapsed(&app), 0.0);
    app.step(0.25);
    assert_eq!(elapsed(&app), 0.25);
}

#[test]
fn systems_only_run_in_their_scene() {
    #[derive(Resource, Default)]
    struct Runs(u32);

    let mut app = App::new("Test", uvec2(16, 16));
    app.insert_resource(Runs::default())
        .add_scenes(Place::Home)
        .add_systems(
            Update,
            (|mut runs: ResMut<Runs>| runs.0 += 1).run_if(in_scene(Place::Away)),
        );
    app.start().unwrap();
    app.step(0.1);
    assert_eq!(app.world().resource::<Runs>().0, 0);
    app.execute("scene away").unwrap();
    app.step(0.1);
    assert_eq!(app.world().resource::<Runs>().0, 1);
}

#[test]
fn commands_are_systems_with_arguments() {
    #[derive(Resource, Default)]
    struct Greeted(Vec<String>);

    let mut app = App::new("Test", uvec2(16, 16));
    app.insert_resource(Greeted::default()).add_command(
        "greet",
        "Say hello",
        |In(name): In<String>, mut greeted: ResMut<Greeted>| {
            if name.is_empty() {
                return Err("Greet who?".to_string());
            }
            greeted.0.push(name.clone());
            Ok(format!("Hello {name}"))
        },
    );
    assert_eq!(
        app.execute("  greet  Ada Lovelace \n").unwrap(),
        "Hello Ada Lovelace"
    );
    assert_eq!(app.execute("greet").unwrap_err(), "Greet who?");
    assert_eq!(app.world().resource::<Greeted>().0, ["Ada Lovelace"]);

    assert!(app.execute("help").unwrap().contains("greet - Say hello"));
    assert!(app.execute("nope").is_err());
    assert_eq!(app.execute("").unwrap(), "");
}

#[test]
#[should_panic(expected = "built in")]
fn commands_cannot_replace_built_in_ones() {
    App::new("Test", uvec2(16, 16)).add_command("var", "", |_: In<String>| Ok(String::new()));
}

#[test]
fn quitting_from_the_console() {
    let mut app = App::new("Test", uvec2(16, 16));
    assert!(!app.should_exit());
    app.execute("quit").unwrap();
    assert!(app.should_exit());
}

#[test]
fn messages_do_not_pile_up() {
    #[derive(Message)]
    struct Ping;

    let mut app = App::new("Test", uvec2(16, 16));
    app.add_message::<Ping>()
        .add_systems(Update, |mut pings: MessageWriter<Ping>| {
            pings.write(Ping);
        });
    app.start().unwrap();
    for _ in 0..10 {
        app.step(0.1);
    }
    assert!(app.world().resource::<Messages<Ping>>().len() <= 2);
}

#[test]
fn a_missing_asset_stops_the_start() {
    #[derive(rust_embed::Embed)]
    #[folder = "../../../assets/render/"]
    struct Files;

    #[derive(Resource)]
    struct Assets;

    impl LoadAssets for Assets {
        fn load(loader: &mut Loader) -> Result<Self, borka::Error> {
            loader.texture("textures/ball.png")?;
            loader.texture("textures/nope.png")?;
            Ok(Self)
        }
    }

    let mut app = App::new("Test", uvec2(16, 16));
    app.load_assets::<Files, Assets>();
    let error = app.start().unwrap_err();
    assert_eq!(
        error.to_string(),
        "asset \"textures/nope.png\" does not exist"
    );
}
