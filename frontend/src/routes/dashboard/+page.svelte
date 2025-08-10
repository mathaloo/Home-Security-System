<script lang="ts">
    import { goto } from "$app/navigation";
    import { Camera } from "$lib/camera";
    import * as Nav from "$lib/components/ui/navigation-menu/index"
    import { Session } from "$lib/session";
    import { onMount } from "svelte";
    import Feed from "./Feed.svelte";

    let cameras: Array<Camera> = $state([]);

    onMount(() => {
        if (!Session.isAuthenticated()) {
            goto("/login");
        }

        Session.fetchAllCameras().then(() => {
            Session.getCameras().forEach(camera => {
                camera.ws = new WebSocket("ws://localhost:8888/wss/stream/" + camera.id);
                cameras.push(camera);                
            });
        });
    });
</script>

<div class="nav-div">
    <Nav.Root>
      <Nav.List>
        <Nav.Item>
            <Nav.Link href="/dashboard">Dashboard</Nav.Link>
        </Nav.Item>
        <Nav.Item>
            <Nav.Link href="/about">About</Nav.Link>
        </Nav.Item>
        <Nav.Item>
            <Nav.Link href="/recordings">Recordings</Nav.Link>
        </Nav.Item>
      </Nav.List>
    </Nav.Root>
</div>

<div class="feeds">
{#each cameras as camera}
    <Feed {camera}/>
{/each}
</div>

<style>
    .feeds {
        display: flex;
        flex-direction: row;
        flex-wrap: wrap;
        justify-content: flex-start;
    }
</style>