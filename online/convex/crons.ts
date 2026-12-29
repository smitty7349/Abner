import {cronJobs} from 'convex/server';
import {internal} from './_generated/api';
const crons=cronJobs();
crons.interval('Expire inactive rooms',{minutes:10},internal.rooms.clean);
export default crons;
